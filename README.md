# Minishell
We created a minishell: a simplified, Unix-style command interpreter written entirely in C++.

## Usage
To run the program:

```shell
./minishell
```

## Supported Features 

The minishell supports: 
* Displays a command prompt and accepts user input
* Built-in Commands:
  * 'cd' - Changes the current working directory
  * 'pwd' - Displays the current working directory
  * 'echo' - Displays texts in terminal
  * 'export' - Sets environment variables
  * 'unset' - Removes environment variables
  * 'exit' - Exits minishell
* System executables available from the environment (`ls`, `cat`, `grep`, etc.)
* Redirections:
  * `>` redirects output
  * `>>` redirects output in append mode
  * `<` redirects input
* Pipes `|`:
  * Redirects output from one command to input of the next.
  * Supports single and multi-stage pipelines.
* Background processes and job control:
  * command & — run command in the background; the prompt returns immediately.
  * jobs — list currently tracked background jobs, with an index, PID, and status (Running, Stopped, Done).
  * fg %N — bring job N to the foreground and wait for it.
  * bg %N — resume a stopped job N in the background.
  * Ctrl+C (SIGINT) must interrupt the foreground job only, never the shell itself.
  * Ctrl+Z (SIGTSTP) must stop the foreground job and return it to the job list as Stopped.
* Command History
  * Up and down arrows to navigate previously entered commands
* Handles invalid command syntax and unknown commands.
* Implements variable expansion and wildcards

--
Made by Artisom and Sara
