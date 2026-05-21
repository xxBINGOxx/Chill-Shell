# 🐚 Chill-Shell

A custom Unix shell built in C as part of an Operating Systems course project.  
Chill-Shell implements the core mechanics of a real shell: command execution, I/O redirection, piping, background processes, signal handling, and built-in commands — all from scratch.

---

## ✨ Features

| Feature | Description |
|---|---|
| **Command execution** | Run any external program available in your `PATH` (e.g. `ls`, `cat`, `ps`) |
| **Built-in commands** | `cd`, `exit`, `help`, `type`, `kill` implemented directly in the shell |
| **I/O Redirection** | `>` overwrite, `>>` append, `<` input redirection |
| **Piping** | Connect two commands with `\|` (e.g. `ls \| grep .c`) |
| **Background execution** | Run commands in the background with `&` |
| **Signal handling** | Ctrl+C (`SIGINT`) is ignored by the shell but correctly interrupts child processes |
| **Tab completion** | Auto-complete commands and file names using the Tab key |
| **Command history** | Browse previous commands with the Up/Down arrow keys |
| **Colored prompt** | Displays current working directory in a colored prompt |

---

## 🗂 Project Structure

```
Chill-Shell/
├── shell.c      # Full shell source code
├── Makefile     # Build configuration
└── README.md    # This file
```

---

## 🔧 How to Build

### Prerequisites

Make sure you have GCC and the GNU Readline library installed:

```bash
sudo apt install gcc libreadline-dev
```

### Compile

```bash
make
```

This runs:

```bash
gcc -Wall -g -o Chill-Shell shell.c -lreadline
```

| Flag | Purpose |
|---|---|
| `-Wall` | Enable all compiler warnings |
| `-g` | Embed debug symbols for use with `gdb` |
| `-o Chill-Shell` | Name the output executable |
| `-lreadline` | Link the GNU Readline library |

### Clean

```bash
make clean
```

---

## 🚀 How to Run

```bash
./Chill-Shell
```

You will see the prompt:

```
Chill-Shell:/current/directory$
```

---

## 📖 Built-in Commands

| Command | Description |
|---|---|
| `cd <dir>` | Change the current directory |
| `help` | Display available commands and features |
| `type <cmd>` | Show whether a command is a built-in or an external program |
| `kill [-sig] <pid>` | Send a signal to a process (default: `SIGTERM`). Example: `kill -9 1234` |
| `exit` | Exit Chill-Shell by breaking the main loop|

---

## 💡 Usage Examples

```bash
# List files and filter by extension
ls | grep .c

# Write output to a file (overwrite)
echo "hello" > output.txt

# Append to a file
echo "world" >> output.txt

# Read input from a file
cat < output.txt

# Run a process in the background
sleep 10 &

# Change directory
cd /home/user/projects

# Check if a command is built-in or external
type ls
type cd

# Send SIGKILL to a process
kill -9 1234
```

---

## ⚙️ How It Works

Chill-Shell follows the classic **read → parse → execute** loop:

1. **Read** — `readline()` displays the prompt and reads a line with full line-editing support.
2. **Parse** — `strtok()` splits the input on spaces into an argument array. Special tokens (`|`, `&`, `>`, `>>`, `<`) are detected.
3. **Execute** — one of three paths is taken:
   - **Built-in**: handled directly inside the shell process (e.g. `chdir()` for `cd`).
   - **Pipe**: two child processes are forked and connected via `pipe()` + `dup2()`.
   - **External command**: `fork()` creates a child; the child calls `execvp()` to run the program; the parent calls `waitpid()` (foreground) or continues immediately (background with `&`).

### Key System Calls Used

| System Call | Purpose |
|---|---|
| `fork()` | Create a child process |
| `execvp()` | Replace a child process image with a new program |
| `waitpid()` | Wait for a child to finish; `WNOHANG` reaps zombies non-blocking |
| `pipe()` | Create a kernel buffer between two processes |
| `dup2()` | Redirect file descriptors for I/O redirection and pipes |
| `open()` | Open or create files for redirection |
| `signal()` | Set `SIGINT` to `SIG_IGN` in the parent, `SIG_DFL` in children |
| `kill()` | Send a signal to any process by PID |
| `chdir()` | Change the working directory (used by built-in `cd`) |

---

## 📚 References

- [GNU C Library — System Calls](https://www.gnu.org/software/libc/manual/)
- [GNU Readline Library](https://tiswww.case.edu/php/chet/readline/rltop.html)
- [Linux man pages](https://man7.org/linux/man-pages/)

---

> *"The terminal is the canvas. The shell is the painter."*
