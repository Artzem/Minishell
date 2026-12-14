"""Run manually with python3 tests/test_easy.py [path/to/Shell]. POSIX, standard library only.

Required scope follows the requested features and repository command syntax.
Bash extensions (quotes, substitutions, brace expansion, etc.) are unscored.
Each row is one test. Steps check output, files, status or terminal behavior.
"""
import errno
import fcntl
import os
from pathlib import Path
import pty
import re
import resource
import select
import signal
import struct
import subprocess
import sys
import tempfile
import termios
import time


class Session:
    def __init__(self, binary, root):
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            try:
                os.chdir(root)
                resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
                fcntl.ioctl(0, termios.TIOCSWINSZ, struct.pack("HHHH", 40, 4096, 0, 0))
                os.execve(binary, [str(binary)], dict(
                    HOME=str(root / "home"), PATH="/usr/bin:/bin", TERM="dumb",
                    LC_ALL="C", TMPDIR=str(root), INPUTRC="/dev/null"))
            finally:
                os._exit(126)
        os.set_blocking(self.fd, False)

    def close(self):
        # ExternalCommand puts each child in a separate process group.
        try:
            if self.pid:
                try:
                    os.kill(self.pid, signal.SIGSTOP)
                except ProcessLookupError:
                    pass
                pids = subprocess.check_output(
                    ["/bin/ps", "-A", "-o", "pid="], timeout=2).split()
                for raw in pids:
                    pid = int(raw)
                    try:
                        if pid > 1 and pid != self.pid and os.getsid(pid) == self.pid:
                            os.kill(pid, signal.SIGKILL)
                    except (ProcessLookupError, PermissionError):
                        pass
        finally:
            os.close(self.fd)
            if self.pid:
                try:
                    os.kill(self.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
                os.waitpid(self.pid, 0)

    def read(self, exiting=False, data=b""):
        while True:
            if not select.select([self.fd], [], [], 3)[0]:
                raise TimeoutError("terminal stalled", data[-200:])
            try:
                chunk = os.read(self.fd, 65536)
            except OSError as exc:
                if exc.errno != errno.EIO:
                    raise
                chunk = b""
            if not chunk:
                if not exiting:
                    raise RuntimeError("unexpected shell termination", data[-200:])
                _, status = os.waitpid(self.pid, 0)
                self.pid = None
                return os.waitstatus_to_exitcode(status)
            data += chunk
            if len(data) > 1000000:
                raise RuntimeError("excessive output")
            if not exiting and data.endswith(b">> ") and (data == b">> " or b"\n" in data):
                return data[:-3].decode(errors="replace").replace("\r", "")

    def command(self, cmd, exiting=False):
        line, _, key = cmd.partition(" [Ctrl-")
        if cmd == "[Ctrl-D]":
            payload = b"\x04"
        elif cmd == "[Up]":
            payload = b"\x1b[A\n"
        else:
            payload = (line + "\n").encode()
        # Give Readline time to disable terminal echo after printing the prompt.
        time.sleep(.025)
        if os.write(self.fd, payload) != len(payload):
            raise RuntimeError("partial terminal write")
        pending = b""
        if key:
            # Wait for terminal handoff before sending the actual control byte.
            until = time.monotonic() + 2
            while os.tcgetpgrp(self.fd) in (0, self.pid):
                if time.monotonic() > until:
                    raise TimeoutError("no foreground child")
                # Drain the PTY during handoff and preserve the echo for read().
                if select.select([self.fd], [], [], .01)[0]:
                    chunk = os.read(self.fd, 65536)
                    if not chunk:
                        raise RuntimeError("unexpected shell termination")
                    pending += chunk
                    if len(pending) > 1000000:
                        raise RuntimeError("excessive output")
            time.sleep(.05)
            os.write(self.fd, b"\x03" if key == "C]" else b"\x1a")
        result = self.read(exiting, pending)
        if exiting:
            return result
        # Readline echoes one input line. Never count that as command output.
        _, newline, output = result.partition("\n")
        if not newline and result:
            raise RuntimeError("incomplete terminal response", result)
        return output


def normalize(value):
    return [line.rstrip() for line in value.splitlines()]


def check(binary, root, steps):
    session = None
    cmd, expected = "startup", ">> "
    try:
        for cmd, expected in steps:
            if cmd.startswith("file "):
                actual = (root / cmd[5:]).read_text()
            elif cmd == "restart":
                session.close()
                session = None
                continue
            elif cmd == "wait":
                time.sleep(expected)
                continue
            else:
                if session is None:
                    session = Session(binary, root)
                    session.read()
                actual = session.command(cmd, isinstance(expected, int) or expected == NONZERO)
            if expected is None:  # intermediate action must return a prompt
                continue
            if expected == NONZERO:
                ok = actual > 0
            elif isinstance(expected, int):
                ok = actual == expected
            elif expected.startswith("regex "):
                ok = re.fullmatch(expected[6:], actual.strip(), re.S) is not None
            else:
                expected = expected.replace("{cwd}", str(root))
                ok = normalize(actual) == normalize(expected)
            if not ok:
                return "FAIL", cmd, expected, actual
        return "PASS", "", "", ""
    except Exception as exc:
        return ("TIMEOUT" if isinstance(exc, TimeoutError) else "FAIL",
                cmd, expected if expected is not None else "prompt", repr(exc))
    finally:
        signal.setitimer(signal.ITIMER_REAL, 0)
        if session:
            session.close()


def deadline(*_):
    raise TimeoutError("12 second test limit")


def main():
    default = Path(__file__).resolve().parents[1] / "cmake-build-debug" / "Shell"
    binary = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else default
    if not binary.is_file() or not os.access(binary, os.X_OK):
        sys.exit(f"Missing executable {binary}. Supply the built Shell path.")
    signal.signal(signal.SIGALRM, deadline)
    start = time.monotonic()
    counts = dict(PASS=0, FAIL=0, SKIP=0, TIMEOUT=0)
    for number, (name, source, reason, steps) in enumerate(CASES, 1):
        print(f"\n{number:02}  {name}  |  {source}")
        commands = [c or "[Enter]" for c, _ in steps if not c.startswith("file ")]
        if len(commands) > 15:
            commands = commands[:4] + [f"... {len(commands)-7} more ..."] + commands[-3:]
        print("Command:", " → ".join(commands), flush=True)
        with tempfile.TemporaryDirectory(prefix="minishell-") as directory:
            root = Path(directory).resolve()
            (root / "home").mkdir()
            (root / "sub").mkdir()
            for filename in ("a.txt", "b.txt", ".hidden.txt", "sub/c.txt"):
                (root / filename).write_text("blue\nred\n")
            (root / "large").write_text("x\n" * 100000)
            for i in range(100):
                (root / f"item{i:03}").touch()
            signal.setitimer(signal.ITIMER_REAL, 12)
            status, step, expected, actual = check(binary, root, steps)
        counts[status] += 1
        print("FAIL (TIMEOUT)" if status == "TIMEOUT" else status)
        if status != "PASS":
            if isinstance(actual, str) and len(actual) > 2000:
                actual = actual[:1000] + f"... ({len(actual)} characters in total)"
            print(f"Step: {step!r}\nExpected: {expected!r}\nActual: {actual!r}")
            print("Possible reason:", reason)
    passed = counts["PASS"]
    failed = counts["FAIL"] + counts["TIMEOUT"]
    total = len(CASES)
    print(f"\nTotal {total} | Passed {passed} | Failed {failed} | Skipped {counts['SKIP']}"
          f" | Timeouts {counts['TIMEOUT']} (included in failed)"
          f" | Pass {100 * passed / total:.1f}% | Time {time.monotonic() - start:.2f}s")
    return int(bool(failed))


NONZERO = "nonzero exit status"
PWD = "Current Working Directory: {cwd}"
RUN = r"regex 1 sleep \d+ Running"
STOP = r"regex 1 sleep \d+ Stopped"
DONE = r"regex 1 sleep \d+ Done"
ERROR = "regex .+"
HISTORY = "file home/.minishell_history"

CASES = [
    ("Print directory", "PwdCommand.cpp", "getcwd or directory output failed.",
     [("pwd", PWD)]),
    ("Enter subdirectory", "CdCommand.cpp", "chdir did not affect the shell.",
     [("cd sub", ""), ("pwd", PWD + "/sub")]),
    ("Return to parent", "CdCommand.cpp", "Relative path resolution failed.",
     [("cd sub", ""), ("pwd", PWD + "/sub"), ("cd ..", ""), ("pwd", PWD)]),
    ("Echo words", "EchoCommand.cpp", "Check argument iteration and the missing return value.",
     [("echo hello world", "hello world")]),
    ("Blank echo", "EchoCommand.cpp", "Echo must emit a newline and return normally.",
     [("echo", "\n")]),
    ("Exit normally", "shell.cpp", "The read loop did not exit cleanly.",
     [("exit", 0)]),
    ("Numeric exit", "ExitCommand.cpp", "Exit ignored the numeric argument.",
     [("exit 17", 17)]),
    ("EOF", "shell.cpp", "Readline EOF was mishandled.",
     [("[Ctrl-D]", 0)]),
    ("PATH lookup", "ExternalCommand.cpp", "Check execvp and argv.",
     [("printf hello", "hello")]),
    ("Absolute executable", "ExternalCommand.cpp", "Absolute path or arguments were lost.",
     [("/bin/echo one two", "one two")]),
    ("External file reader", "ExternalCommand.cpp", "Child inherited the wrong directory or arguments.",
     [("cat a.txt", "blue\nred")]),
    ("Export to child", "ExportCommand.cpp", "setenv did not reach the child.",
     [("export COLOR=green", ""), ("printenv COLOR", "green")]),
    ("Expand variable", "parser.cpp", "Dollar token lookup failed.",
     [("export COLOR=green", ""), ("/bin/echo $COLOR", "green")]),
    ("Unset variable", "UnsetCommand.cpp", "Variable remained in the environment.",
     [("export V=ok", ""), ("printenv V", "ok"), ("unset V", ""), ("printenv V", "")]),
    ("Expand HOME", "parser.cpp", "Inherited HOME was lost.",
     [("/bin/echo $HOME", "{cwd}/home")]),
    ("Match filenames", "parser.cpp", "Check glob ordering and hidden files.",
     [("/bin/echo *.txt", "a.txt b.txt")]),
    ("Create output", "Executor.cpp", "stdout was not redirected.",
     [("printf fresh > out", ""), ("file out", "fresh")]),
    ("Truncate output", "Executor.cpp", "Existing bytes survived overwrite.",
     [("printf x > a.txt", ""), ("file a.txt", "x")]),
    ("Append output", "Executor.cpp", "Check O_APPEND.",
     [("printf end >> a.txt", ""), ("file a.txt", "blue\nred\nend")]),
    ("Read redirected input", "Executor.cpp", "stdin did not point to the file.",
     [("cat < a.txt", "blue\nred")]),
    ("Builtin output", "Executor.cpp", "Builtin stdout was not flushed before restoration.",
     [("pwd > out", ""), ("file out", PWD)]),
    ("Two-stage pipeline", "parser.cpp / Executor.cpp", "Pipe stages are not split or connected.",
     [("printf blue | tr a-z A-Z", "BLUE")]),
    ("Empty jobs list", "JobsCommand.cpp", "Fresh shell reported stale jobs.",
     [("jobs", "")]),
    ("Background job", "JobManager.cpp", "Background child was awaited or not registered.",
     [("sleep 10 &", None), ("jobs", RUN)]),
    ("Save history", "shell.cpp", "History was not written under HOME.",
     [("pwd", PWD), ("exit", 0), (HISTORY, "regex .*pwd.*")]),
]


if __name__ == "__main__":
    sys.exit(main())
