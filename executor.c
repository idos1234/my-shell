#include "executor.h"

char dest[256];
const char* builting_commands[NUMBER_OF_BUILTIN] = {"cd", "quit"};

bool is_buitlin(char* command) {
    for (int i = 0; i < NUMBER_OF_BUILTIN; ++i)
    {
        if(!strcmp(command, builting_commands[i])) {
            return true;
        }
    }

    return false;
    
}

int execute_cd(char ** argv) {
    if(argv[1] != nullptr && argv[2] != nullptr) {
        return -2;
    }

    if(argv[1] == nullptr || !strcmp(argv[1], "~")) {
        const char* home = getenv("HOME");
        if (home == nullptr) {
            fprintf(stderr, "cd: HOME is not set\n");
            return 0;
        }
        if (chdir(home) != 0) {
            perror("cd");
        }
        return 0;
    }
    return chdir(argv[1]);
}

int execute_quit() {
    return 99;
}

int execute_builtin(char **argv) {
    if(!strcmp(argv[0], "cd")) {
        int code = execute_cd(argv);
        if(code == -1) {
            fprintf(stderr, "Path not found\n\n");
            return 0;
        } else if(code == -2) {
            printf("cd: too many argument\n\n");
        }
        return code;
    } else if(!strcmp(argv[0], "quit")) {
        return execute_quit();
    }

    return -1;
}

void sigint_heredoc_handler(int sig) {
    // nothing to do here, just return to interrupt the read operation
}

int read_heredoc(const char* delimiter) {
    int fds[2];
    if (pipe(fds) == -1) {
        perror("myshell: pipe error");
        return -1;
    }

    // let Ctrl+C interrupt fgets
    struct sigaction sa;
    sa.sa_handler = sigint_heredoc_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    bool ok = true;
    char buffer[1024];
    while (true) {
        printf("> ");
        fflush(stdout);

        if (fgets(buffer, sizeof(buffer), stdin) == nullptr) {
            clearerr(stdin); // clear the error state of stdin
            printf("\n");
            ok = false;
            break;
        }

        // remove trailing newline, carriage return, spaces and tabs
        int len = strlen(buffer);
        while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r' ||
                           buffer[len - 1] == ' '  || buffer[len - 1] == '\t')) {
            buffer[--len] = '\0';
        }

        if (strcmp(buffer, delimiter) == 0) {
            break;
        }

        write(fds[1], buffer, strlen(buffer));
        write(fds[1], "\n", 1);
    }

    // always restore SIGINT to "ignored" - on every path
    signal(SIGINT, SIG_IGN);

    close(fds[1]);      // the writer is done - the reader will see EOF
    if (!ok) {
        close(fds[0]);
        return -1;
    }
    return fds[0];
}

// close all heredoc read-ends in the array (skips -1)
void close_heredocs(int* fds, int n) {
    for (int i = 0; i < n; ++i) {
        if (fds[i] != -1) close(fds[i]);
    }
}

// Detach the standard input by redirecting it to /dev/null
static void detach_stdin(void) {
    int fd = open("/dev/null", O_RDONLY);
    if (fd >= 0) {
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
}

int execute_command(Command* command) {
    if(is_buitlin(command->argv[0])) {
        return execute_builtin(command->argv);
    } else {
        //execute command

        int heredoc_fd = -1;
        if (command->heredoc_delimiter != nullptr) {
            heredoc_fd = read_heredoc(command->heredoc_delimiter);
            if (heredoc_fd == -1) {
                return 0;   // Ctrl+C / Ctrl+D / error - don't run the command
            }
        }

        sigset_t block, old;
        sigemptyset(&block);
        sigaddset(&block, SIGCHLD);
        sigprocmask(SIG_BLOCK, &block, &old);

        pid_t pid = fork();
        
        if (pid < 0) {
            perror("myshell: fork failed");
            sigprocmask(SIG_SETMASK, &old, nullptr);
            if (heredoc_fd != -1) close(heredoc_fd);
            return 0; // return to the prompt line
        }
        else if(pid == 0) {
            if (command->output_filename != nullptr) {
                int fd;

                if(!command->append_output) {
                    fd = open(command->output_filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                } else {
                    fd = open(command->output_filename, O_WRONLY | O_CREAT | O_APPEND, 0644);
                }
                if (fd < 0) {
                    perror("myshell: open error");
                    _exit(EXIT_FAILURE);
                }
                // set stdout - the file
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }

            if (command->input_filename != nullptr) {
                int fd = open(command->input_filename, O_RDONLY, 0644);
                if (fd < 0) {
                    perror("myshell: open error");
                    _exit(EXIT_FAILURE);
                }
                // set stdout - the file
                dup2(fd, STDIN_FILENO);
                close(fd);
            }

            if (heredoc_fd != -1) {
                dup2(heredoc_fd, STDIN_FILENO);
                close(heredoc_fd);
            }

            if (command->is_background && command->input_filename == nullptr && heredoc_fd == -1) {
                detach_stdin();
            }

            if (command->is_background) {
                // If the command is to be run in the background, we can ignore SIGINT
                signal(SIGINT, SIG_IGN);
            } else {
                // For foreground processes, restore the default behavior for SIGINT
                signal(SIGINT, SIG_DFL);
            }

            sigprocmask(SIG_SETMASK, &old, nullptr);

            //child - execute command
            execvp(command->argv[0], command->argv);

            perror("myshell");
            _exit(EXIT_FAILURE);
        } else if(pid > 0) {  
            if (heredoc_fd != -1) {
                close(heredoc_fd);
            }

            if (command->is_background) {
                // Background process: print the PID and don't block waiting for it
                printf("[%d]\n", pid);
                fflush(stdout); // Ensure the output is printed immediately
                sigprocmask(SIG_SETMASK, &old, nullptr);
            } else {
                // Foreground process: block and wait for completion
                int status = 0;
                pid_t terminated_pid = waitpid(pid, &status, 0);
                sigprocmask(SIG_SETMASK, &old, nullptr);
                
                if (WIFSIGNALED(status)) {
                    // Child was abnormally terminated by a signal
                    int signal_num = WTERMSIG(status);
                    printf("[Parent] Child %d was killed by signal: %d\n", terminated_pid, signal_num);
                    return 0;
                }
            }
        }
    }
    
    return 0;
}

int execute_pipeline(Pipeline* pipeline) {
    // if it is single command - just run it
    if (pipeline->command_count == 1) {
        if(pipeline->is_background) {
            pipeline->commands[0].is_background = true;
        }
        return execute_command(&pipeline->commands[0]);
    }

    // read all heredocs first, in the parent, before forking anything
    int heredoc_fds[pipeline->command_count];
    for (int i = 0; i < pipeline->command_count; ++i) {
        heredoc_fds[i] = -1;
    }
    for (int i = 0; i < pipeline->command_count; ++i) {
        if (pipeline->commands[i].heredoc_delimiter != nullptr) {
            heredoc_fds[i] = read_heredoc(pipeline->commands[i].heredoc_delimiter);
            if (heredoc_fds[i] == -1) {
                close_heredocs(heredoc_fds, pipeline->command_count);
                return 0;   // Ctrl+C / Ctrl+D / error - don't run the pipeline
            }
        }
    }

    pid_t pids[pipeline->command_count];
    int started = 0;

    int num_pipes = pipeline->command_count - 1;
    // all pipes' file descriptors
    int pipe_fds[2 * num_pipes];

    // create all pipes
    for (int i = 0; i < num_pipes; i++) {
        if (pipe(pipe_fds + i * 2) < 0) {
            perror("myshell: pipe failed");
            for (int j = 0; j < i * 2; j++) close(pipe_fds[j]);
            close_heredocs(heredoc_fds, pipeline->command_count);
            return 0;
        }
    }

    pid_t pid;
    for (int i = 0; i < pipeline->command_count; ++i)
    {
        pid = fork();
        if(pid < 0) {
            perror("myshell: fork failed");
            break;
        }
        else if (pid == 0) {  
            // handle the input
            if (pipeline->commands[i].input_filename != nullptr) {
                // direction for input file 
                int fd_in = open(pipeline->commands[i].input_filename, O_RDONLY);
                if (fd_in < 0) {
                    perror("myshell: open input error");
                    _exit(EXIT_FAILURE);
                }
                dup2(fd_in, STDIN_FILENO);
                close(fd_in);
            } else if (i > 0) {
                // if there isn't file - take last command as input
                dup2(pipe_fds[(i - 1) * 2], STDIN_FILENO);
            }

            // a heredoc overrides any other input (like in bash)
            if (heredoc_fds[i] != -1) {
                dup2(heredoc_fds[i], STDIN_FILENO);
            }

            // the first command of a background pipeline must not read the terminal
            if (i == 0 && pipeline->commands[0].is_background
                && pipeline->commands[0].input_filename == nullptr && heredoc_fds[0] == -1) {
                detach_stdin();
            }

            // handle output
            if (pipeline->commands[i].output_filename != nullptr) {
                int fd_out;
                if (!pipeline->commands[i].append_output) {
                    fd_out = open(pipeline->commands[i].output_filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                } else {
                    fd_out = open(pipeline->commands[i].output_filename, O_WRONLY | O_CREAT | O_APPEND, 0644);
                }
                if (fd_out < 0) {
                    perror("myshell: open output error");
                    _exit(EXIT_FAILURE);
                }
                dup2(fd_out, STDOUT_FILENO);
                close(fd_out);
            } else if (i < num_pipes) {
                // if there isn't file - take next command as output
                dup2(pipe_fds[i * 2 + 1], STDOUT_FILENO);
            }

            if (pipeline->commands[i].is_background) {
                // If the command is to be run in the background, we can ignore SIGINT
                signal(SIGINT, SIG_IGN);
            } else {
                // For foreground processes, restore the default behavior for SIGINT
                signal(SIGINT, SIG_DFL);
            }

            // close all pipes' file descriptors
            for (int j = 0; j < 2 * num_pipes; j++) {
                close(pipe_fds[j]);
            }

            close_heredocs(heredoc_fds, pipeline->command_count);

            // run the commands
            if(is_buitlin(pipeline->commands[i].argv[0])) {
                int code = execute_builtin(&pipeline->commands[i].argv[0]);
                fflush(stdout);
                _exit(code == 99 ? 0 : code);
            } else {
                execvp(pipeline->commands[i].argv[0], pipeline->commands[i].argv);
                perror("myshell: exec error");
                _exit(EXIT_FAILURE);
            }
        } else {
            pids[started++] = pid;
        }
    }

    
    for (int j = 0; j < 2 * num_pipes; j++) {
        close(pipe_fds[j]);
    }

    close_heredocs(heredoc_fds, pipeline->command_count);

    if (pipeline->is_background) {
        // Background process: print the PID and don't block waiting for it
        if(started > 0) {
            printf("[%d]\n", pids[started - 1]);
            fflush(stdout); // Ensure the output is printed immediately
        }
    } else {

        // wait for child proccess
        for (int j = 0; j < started; j++) {
            int status;
            pid_t terminated_pid = waitpid(pids[j], &status, 0);
            if (terminated_pid == -1) {
                continue;
            }

            if (WIFSIGNALED(status)) {
                // Child was abnormally terminated by a signal
                int signal_num = WTERMSIG(status);
                printf("[Parent] Child %d was killed by signal: %d\n", terminated_pid, signal_num);
            }
            
        }
    }

    return 0;
}

int execute_background_job(BackgroundJob *bg_job) {
    for (int i = 0; i < bg_job->pipeline_count; ++i)
    {
        Pipeline *pipeline = &bg_job->pipelines[i];
        if (pipeline->command_count <= 0) {
            continue;
        }

        int code = execute_pipeline(pipeline);
        if (code != 0) {
            return code;
        }
    }

    return 0;
}