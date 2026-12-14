"""Run manually with python3 tests/test_hard.py [path/to/Shell]. POSIX, standard library only.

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
    ("Interrupt foreground", "SignalHandler.cpp", "Check terminal handoff and child SIGINT disposition.",
     [("sleep 10 [Ctrl-C]", None), ("jobs", ""), ("pwd", PWD)]),
    ("Suspend foreground", "SignalHandler.cpp / ExternalCommand.cpp", "SIGTSTP or WUNTRACED handling failed.",
     [("sleep 10 [Ctrl-Z]", None), ("jobs", STOP)]),
    ("Resume in background", "BgCommand.cpp", "SIGCONT did not resume the stopped group.",
     [("sleep 10 [Ctrl-Z]", None), ("jobs", STOP), ("bg %1", ""), ("jobs", RUN)]),
    ("Foreground running job", "FgCommand.cpp", "fg failed to transfer control or record completion.",
     [("sleep 10 &", None), ("jobs", RUN), ("fg %1 [Ctrl-C]", None), ("jobs", DONE)]),
    ("Stop a resumed job again", "FgCommand.cpp", "Repeated stop lost the job ID or terminal.",
     [("sleep 10 [Ctrl-Z]", None), ("bg %1", ""), ("jobs", RUN),
      ("fg %1 [Ctrl-Z]", None), ("jobs", STOP), ("pwd", PWD)]),
    ("Independent process groups", "JobManager.cpp / FgCommand.cpp", "Signal reached the wrong group.",
     [("sleep 10 &", None), ("sleep 10 &", None), ("fg %2 [Ctrl-C]", None),
      ("jobs", r"regex 1 sleep \d+ Running\n2 sleep \d+ Done")]),
    ("Background burst", "JobManager.cpp", "Job IDs or completion events were lost.",
     [("sleep 0 &", None)] * 12 + [("wait", .5),
      ("jobs", "regex " + "\n".join(fr"{i} sleep \d+ Done" for i in range(1, 13)))]),
    ("Three pipeline stages", "Executor.cpp", "Intermediate pipe endpoints are missing.",
     [("cat a.txt | grep blue | tr a-z A-Z", "BLUE")]),
    ("Pipeline exceeds pipe capacity", "Executor.cpp", "Stages must run concurrently and close unused descriptors.",
     [("cat large | wc -l", "regex 100000")]),
    ("Pipe into redirected output", "Executor.cpp", "Output redirection bypassed the pipeline.",
     [("cat a.txt | grep red > out", ""), ("file out", "red")]),
    ("Separate input and output", "parser.cpp / Executor.cpp", "The parser stores only one file path.",
     [("tr a-z A-Z < a.txt > out", ""), ("file out", "BLUE\nRED"), ("file a.txt", "blue\nred")]),
    ("Restore descriptors repeatedly", "Executor.cpp", "Repeated dup2 operations damaged shell descriptors.",
     [("printf x >> log", ""), ("cat < a.txt", "blue\nred")] * 40
     + [("file log", "x" * 40), ("pwd", PWD)]),
    ("Large wildcard expansion", "parser.cpp", "Glob expansion lost or reordered filenames.",
     [("/bin/echo item*", " ".join(f"item{i:03}" for i in range(100)))]),
    ("Nested wildcard after cd", "parser.cpp / CdCommand.cpp", "Glob used the wrong working directory.",
     [("cd sub", ""), ("/bin/echo *.txt ../*.txt", "c.txt ../a.txt ../b.txt")]),
    ("Variables and glob to file", "parser.cpp / Executor.cpp", "Expansion and output routing interfered.",
     [("export V=tag", ""), ("/bin/echo $V *.txt $V > out", ""),
      ("file out", "tag a.txt b.txt tag")]),
    ("Embedded equals and unset", "ExportCommand.cpp / UnsetCommand.cpp", "Assignment split beyond the first equals sign.",
     [("export V=a=b=c", ""), ("printenv V", "a=b=c"), ("unset V", ""),
      ("/bin/echo start $V end", "start end")]),
    ("Environment churn", "ExportCommand.cpp", "Repeated updates left stale values.",
     [(f"export V=value{i}", "") for i in range(60)] + [("printenv V", "value59")]),
    ("History across sessions", "shell.cpp", "Previous history was overwritten or read from the wrong HOME.",
     [("/bin/echo first", "first"), ("[Ctrl-D]", 0), ("restart", None),
      ("/bin/echo second", "second"), ("[Ctrl-D]", 0),
      (HISTORY, "regex .*first.*second.*")]),
    ("Recall after restart", "shell.cpp", "Readline did not load the saved command.",
     [("/bin/echo remembered", "remembered"), ("[Ctrl-D]", 0), ("restart", None),
      ("[Up]", "remembered")]),
    ("History after numeric exit", "ExitCommand.cpp / shell.cpp", "Direct exit may bypass write_history.",
     [("/bin/echo persist", "persist"), ("exit 7", 7), (HISTORY, "regex .*persist.*")]),
]


if __name__ == "__main__":
    sys.exit(main())
