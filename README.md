# myshell: A C++ Mini-Shell

`myshell` is a lightweight, custom-built Unix shell implemented in C++. It provides a basic command-line interface, supporting essential features like command execution, I/O redirection, multi-stage pipelines, and background process management.

## Features

This shell parses user input and executes commands by managing child processes, pipes, and file descriptors.

* **Command Execution:** Executes any command found in the system's `PATH` (e.g., `ls`, `grep`, `python`) using `execvp`.
* **Built-in Commands:**
    * `exit`: Gracefully terminates the `myshell` process.
    * `cd [path]`: Changes the current working directory. Handles `cd` with no arguments to navigate to the `$HOME` directory.
* **Piping (`|`):** Supports multi-stage pipelines, allowing the standard output of one command to be piped as the standard input of the next.
    * *Example:* `ls -l | grep .txt | wc -l`
* **I/O Redirection:**
    * **Input (`<`):** Redirects standard input from a file.
        * *Example:* `sort < file.txt`
    * **Output (Overwrite) (`>`):** Redirects standard output to a file, overwriting it if it exists.
        * *Example:* `echo "hello" > out.txt`
    * **Output (Append) (`>>`):** Redirects standard output to a file, appending to it.
        * *Example:* `echo "world" >> out.txt`
    * **Error (Overwrite) (`2>`):** Redirects standard error to a file, overwriting it.
        * *Example:* `find / -name "test" 2> err.txt`
    * **Combined Output & Error (Append) (`>>&`):** Redirects both standard output and standard error to the same file in append mode.
        * *Example:* `make &>> build.log`
* **Process Management:**
    * **Background Jobs (`&`):** Run commands and pipelines in the background, allowing the shell to immediately accept new input.
        * *Example:* `sleep 10 &`
    * **Signal Handling:**
        * `SIGINT` (Ctrl+C) is ignored by the main `myshell` process to prevent it from terminating, but child processes will terminate as expected.
        * `SIGCHLD` is handled to automatically reap "zombie" child processes, preventing resource leaks from completed background jobs.
* **Logging:**
    * All child process terminations (both foreground and background) are logged with their Process ID (PID) to a `log.txt` file created in the shell's working directory.

## ⚙️ Getting Started

### Prerequisites

* A C++ compiler (e.g., `g++`)
* `make`

### Building the Shell

1.  Place all the source files (`command.cc`, `command.h`, `tokenizer.cc`, `tokenizer.h`, and `Makefile`) in the same directory.
2.  Open a terminal in that directory and run `make`:

    ```bash
    make
    ```

    This will compile the source files and create a single executable file named `myshell`.

3.  To clean up the build files and remove the executable, run:

    ```bash
    make clean
    ```

## How to Use

1.  Run the executable from your terminal:

    ```bash
    ./myshell
    ```

2.  You will be greeted with the `myshell>` prompt. You can now enter commands.

### Examples

```bash
# Simple command
myshell> ls -l

# Output redirection
myshell> echo "Hello World" > hello.txt
myshell> cat hello.txt

# Input redirection
myshell> sort < hello.txt

# Piping
myshell> ps aux | grep "bash"

# Error redirection
myshell> ./nonexistent_script 2> error.log

# Background process
myshell> sleep 5 &
[1] 12345

# Check the log for termination
myshell> cat log.txt
Child process 12345 terminated.

# Change directory
myshell> cd /tmp
myshell> pwd
/tmp

# Exit the shell
myshell> exit
Good bye!!
```

### Implementation Details
The shell is built from two main components: a Tokenizer and a Command execution engine.

tokenizer.cc: This component is responsible for reading the raw input string from the user. It splits the line into a std::vector<Token> based on spaces and special operators (|, >, >>, <, &, etc.).

command.cc: This file contains the core logic for parsing and execution.

parse(): This function consumes the token vector and builds a Command structure. It identifies simple commands and sets up the file paths and flags for I/O redirection and background execution.

execute(): This is the main execution engine.

It checks for built-in commands (exit, cd).

For external commands, it saves the default stdin, stdout, and stderr.

It creates all necessary pipes for a pipeline.

It loops through each SimpleCommand in the pipeline, fork()-ing a new child process for each one.

In the child process: It correctly sets up the file descriptors using dup2() to connect pipes, redirect I/O from/to files, and then calls execvp() to run the command.

In the parent process: It closes all pipe ends. If the command is not a background job, it calls waitpid() for each child to wait for the entire pipeline to complete. If it is a background job, it returns immediately.

Finally, it restores the default stdin, stdout, and stderr and clears the command structure to be ready for the next prompt.

main(): The entry point of the program. It sets up the signal handlers for SIGINT and SIGCHLD, opens the log.txt file, and starts the main prompt() loop.