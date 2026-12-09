# my-shell

A small interactive Unix shell written in C. It has its own command-line editor (raw terminal mode), tab autocomplete, command history, pipes, I/O redirection, here-documents, background jobs and environment-variable expansion.

## Features

- **Interactive prompt** that shows the current directory: `myshell:/home/user$`
- **Built-in commands**: `cd` and `quit`
- **External commands**, found through `PATH` (`fork` + `execvp`)
- **Pipes**: `ls | grep c | wc -l`
- **Redirection**
  - `>` write output to a file (overwrite)
  - `>>` append output to a file
  - `<` read input from a file
  - `<<` here-document: `cat << EOF`, then lines until a line that equals the delimiter. Works for a single command and inside pipelines (`cat << EOF | wc -l`)
- **Background jobs**: `cmd &` prints the PID and returns to the prompt immediately. Several jobs can be written on one line: `echo A & echo B & echo C`. Finished children are reaped automatically (no zombie processes)
- **Environment variables**: `echo $HOME`. An undefined variable expands to an empty string
- **Line editing**: insert at the cursor, Backspace, Left/Right arrows
- **History**: Up/Down arrows browse the last 100 commands
- **Tab autocomplete**
  - first word: executables found in `PATH` (directories in `PATH` that do not exist are skipped)
  - other words and anything containing a `/`: files and directories (`src/ma<Tab>`)
  - several matches are printed in columns; with more than 50 matches it asks `Display all N possibilities? (y or n)`
- **Signal handling**: the shell itself ignores Ctrl+C and Ctrl+Z, while Ctrl+C still interrupts a running foreground command

## Project structure

| File | Purpose |
|------|---------|
| `main.c` | Entry point. Starts in `$HOME`, sets up signals (`SIGINT`, `SIGTSTP`, `SIGTTIN`, `SIGTTOU` ignored, `SIGCHLD` handler that reaps finished children) and runs the read-execute loop |
| `parser.c` / `parser.h` | Terminal raw mode and line editor, history, tab autocomplete, and parsing of an input line into `BackgroundJob` → `Pipeline` → `Command` structures |
| `executor.c` / `executor.h` | Runs parsed commands: built-ins, `fork`/`execvp`, pipes, redirections, here-documents and background execution |
| `command_struct.c` / `command_struct.h` | The `Command`, `Pipeline` and `BackgroundJob` data structures and the functions that free them |
| `autocomplete_struct.c` / `autocomplete_struct.h` | The `AutocompleteResult` structure and its helpers (sort, de-duplicate, free) |
| `Makefile` | Build rules (with automatic header dependencies) |

### How a line is processed

```
user input
   └─ parse_background_job   split on '&'
        └─ parse_pipeline    split on '|'
             └─ parse_command  tokenize, expand $VARS, extract < > >> <<
                  └─ execute_background_job → execute_pipeline → execute_command
```

## Requirements

- Linux (or another POSIX system with `termios`)
- `gcc` with C23 support (GCC 13 or newer). The code uses `nullptr` and `bool` without `<stdbool.h>`, and the Makefile builds with `-std=gnu2x`
- `make`
- Optional: `valgrind` for memory-leak checks

## Build

```bash
make
```

The result is the executable `my_shell`.

| Target | What it does |
|--------|--------------|
| `make` | Builds `my_shell`. Header changes trigger a rebuild automatically (`.d` dependency files are generated) |
| `make clean` | Removes object files, dependency files and the binary |
| `make valgrind` | Builds and runs the shell under valgrind with full leak checking |

## Run

```bash
./my_shell
```

The shell must be started from a real terminal because it uses `termios`. Piping input into it (`echo ls | ./my_shell`) fails with `tcgetattr: Inappropriate ioctl for device`.

Type `quit` to exit.

## Usage examples

```text
myshell:/home/user$ ls -l
myshell:/home/user$ cd projects
myshell:/home/user/projects$ ls | grep ".c" | wc -l
myshell:/home/user/projects$ echo hello > out.txt
myshell:/home/user/projects$ echo world >> out.txt
myshell:/home/user/projects$ sort < out.txt
myshell:/home/user/projects$ cat << EOF
> first line
> second line
> EOF
myshell:/home/user/projects$ cat << EOF | wc -l
> one
> two
> EOF
2
myshell:/home/user/projects$ sleep 30 &
[12345]
myshell:/home/user/projects$ echo $HOME
myshell:/home/user/projects$ quit
Bye!
```

### Keyboard

| Key | Action |
|-----|--------|
| Tab | Autocomplete command / file name |
| ↑ / ↓ | Previous / next command from history |
| ← / → | Move the cursor |
| Backspace | Delete the character before the cursor |
| Ctrl+C | Interrupt the running foreground command (the shell keeps running) |
| Ctrl+D (inside a here-document) | Cancel the here-document, the command is not executed |

## Built-in commands

| Command | Description |
|---------|-------------|
| `cd [dir]` | Change directory. With no argument, or with `~`, goes to `$HOME`. More than one argument prints an error. If `HOME` is not set it prints `cd: HOME is not set` |
| `quit` | Exit the shell |

## Behavior notes

- **Background output.** A background job keeps running while you type, so its output can appear after the next prompt, and several jobs finish in no fixed order. This is expected (`echo A & echo B & echo C` can print in any order, and the prompt can return before every job has printed).
- **Built-ins inside a pipeline** (for example `cd .. | ls` or `quit | cat`) run in a child process, exactly as in bash. They do not change the directory of the shell and do not close it.
- **Here-documents.** A here-document overrides any other input of its command, including the output of a previous command in the pipeline. In `cat << A | cat << B` both delimiters are requested, one after the other, before anything runs.
- **Failures.** If `fork` or `pipe` fails, the shell prints an error and returns to the prompt instead of exiting.

## Known limitations

- No quoting or escaping: arguments are split on spaces, so `echo "a b"` is not treated as one argument and the quotes are kept
- `$VAR` is expanded only when the whole argument is the variable (`$HOME`, but not `dir/$HOME`)
- No `;`, `&&`, `||`, wildcards (`*`), or command substitution. `~` is supported only by `cd`
- No job control (`jobs`, `fg`, `bg`) and no history saved between sessions
- Input lines are limited to 1024 characters, and the history keeps the last 100 commands
- Here-document text larger than the pipe buffer (64 KB on Linux) makes the shell wait. Trailing spaces and tabs of every here-document line are removed

## Checking for memory leaks

```bash
make valgrind
```

Use the shell as usual (tab completion, pipes, here-documents, background jobs) and type `quit`. The summary should show `definitely lost: 0 bytes in 0 blocks`.

## License

Add a license of your choice (for example MIT) here.
