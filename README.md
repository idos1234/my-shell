# my-shell

A small interactive Unix shell written in C. It has its own command-line editor (raw terminal mode), tab autocomplete, command history, pipes, I/O redirection, here-documents, background jobs and environment-variable expansion.

## Features

- **Interactive prompt** that shows the current directory: `myshell:/home/user$`
- **Built-in commands**: `cd` and `quit`
- **External commands**, found through `PATH` (`fork` + `execvp`)
- **Pipes**: `ls | grep c | wc -l`
- **Redirection** (write a space on both sides of `>`, `>>`, `<` and `<<`)
  - `>` write output to a file (overwrite)
  - `>>` append output to a file
  - `<` read input from a file
  - `<<` here-document: `cat << EOF`, then lines until a line that equals the delimiter. Works for a single command and inside pipelines (`cat << EOF | wc -l`)
- **Background jobs**: `cmd &` prints the PID and returns to the prompt immediately. Several jobs can be written on one line: `echo A & echo B & echo C`. Finished children are reaped automatically (no zombie processes)
- **Environment variables**: `echo $HOME`. An undefined variable expands to an empty string
- **Line editing**: insert at the cursor, Backspace, Left/Right arrows
- **History**: Up/Down arrows browse the last 100 commands. Pressing Down after the newest command shows an empty line. Empty lines are not stored
- **Tab autocomplete**
  - first word: executables found in `PATH` (directories in `PATH` that do not exist are skipped)
  - other words and anything containing a `/`: files and directories, relative or absolute (`src/ma<Tab>`, `/us<Tab>`)
  - several matches are printed in columns; with more than 50 matches it asks `Display all N possibilities? (y or n)`
- **Syntax errors** are reported and never crash the shell (see [Behavior notes](#behavior-notes))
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

If any part of the line is invalid, the parser sets `has_syntax_error` on the `BackgroundJob`, prints one error, and nothing on that line is executed.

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
first line
second line
myshell:/home/user/projects$ cat << EOF | wc -l
> one
> two
> EOF
2
myshell:/home/user/projects$ sleep 30 &
[12345]
myshell:/home/user/projects$ echo $HOME
/home/user
myshell:/home/user/projects$ ls |
myshell: syntax error: missing command
myshell:/home/user/projects$ echo hi >
myshell: syntax error: missing file name after '>'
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
| Ctrl+D or Ctrl+C (inside a here-document) | Cancel the here-document, the command is not executed. Later here-documents keep working |

## Built-in commands

| Command | Description |
|---------|-------------|
| `cd [dir]` | Change directory. With no argument, or with `~`, goes to `$HOME`. More than one argument prints an error. If `HOME` is not set it prints `cd: HOME is not set` |
| `quit` | Exit the shell |

## Behavior notes

- **Syntax errors.** The shell reports an error and runs nothing from that line in these cases:
  - a command with no program name: `ls |`, `| ls`, `ls | | wc`, or only a redirection such as `> file`
  - a redirection operator without a file name or delimiter: `echo hi >`, `echo hi >>`, `echo hi <`, `cat <<`

  This applies to the whole line, including lines with several jobs: `cat & |` starts nothing, because the second job is invalid. The shell keeps running. A line that contains only `&` is ignored silently.
- **Background jobs.**
  - A background job keeps running while you type, so its output can appear after the next prompt, and several jobs finish in no fixed order. This is expected (`echo A & echo B & echo C` can print in any order, and the prompt can return before every job has printed).
  - A background job does not read from the terminal: its standard input is `/dev/null`, unless it has its own `<` file or here-document. For a background pipeline this applies to the first command; the other commands read from the pipe.
  - Background jobs ignore Ctrl+C, so it only stops foreground commands.
- **Built-ins inside a pipeline** (for example `cd .. | ls` or `quit | cat`) run in a child process, exactly as in bash. They do not change the directory of the shell and do not close it.
- **Here-documents.** A here-document overrides any other input of its command, including the output of a previous command in the pipeline. In `cat << A | cat << B` both delimiters are requested, one after the other, before anything runs.
- **Failures.** If `fork` or `pipe` fails, the shell prints an error and returns to the prompt instead of exiting. A command that cannot be started (for example an unknown program) prints an error and the shell continues.

## Known limitations

- `>`, `>>`, `<` and `<<` must be separated from their neighbours by spaces: `echo hi > out.txt` works, but `echo hi>out.txt` passes the text `hi>out.txt` to `echo`. The characters `|` and `&` do not need spaces (`ls|wc`, `sleep 5&`)
- No quoting or escaping: arguments are split on spaces, so `echo "a b"` is not treated as one argument and the quotes are kept
- `$VAR` is expanded only when the whole argument is the variable (`$HOME`, but not `dir/$HOME`)
- No `;`, `&&`, `||`, wildcards (`*`), or command substitution. `~` is supported only by `cd`
- No job control (`jobs`, `fg`, `bg`) and no history saved between sessions
- Input lines are limited to 1024 characters, and the history keeps the last 100 commands
- Here-document text larger than the pipe buffer (64 KB on Linux) makes the shell wait. Trailing spaces and tabs of every here-document line are removed

## Testing

There is no automated test suite. Useful manual checks:

```text
> f              ls |             | ls              ls | | wc      -> syntax error, shell keeps running
echo hi >        echo hi <<       cat & |                          -> syntax error, nothing runs
cat &                                                              -> the prompt keeps accepting input
cat << EOF   (Ctrl+D)   then   cat << EOF ... EOF                  -> the second here-document works
ls /us<Tab>                                                        -> completes from the root directory
```

To catch memory errors, build with AddressSanitizer and run the same checks:

```bash
gcc -Wall -Wextra -std=gnu2x -g -O0 -fsanitize=address,undefined -o my_shell_asan \
    main.c parser.c executor.c command_struct.c autocomplete_struct.c
./my_shell_asan
```

To test the history limit, run `echo 1` ... `echo 105`, then press ↑ 100 times:
the line shows `echo 6`, the oldest command that is still kept.

## Checking for memory leaks

```bash
make valgrind
```

Use the shell as usual (tab completion, pipes, here-documents, background jobs) and type `quit`. The summary should show `definitely lost: 0 bytes in 0 blocks`.

## License

MIT License. See [LICENSE](LICENSE).
