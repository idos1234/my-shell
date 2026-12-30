#include "../include/executor.h"

// Detach the standard input by redirecting it to /dev/null
static void detach_stdin(void) {
    int fd = open("/dev/null", O_RDONLY);
    if (fd >= 0) {
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
}

// ************************Command************************

void handle_command_child(Command* command, sigset_t* old, int heredoc_fd) {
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

    sigprocmask(SIG_SETMASK, old, nullptr);

    //child - execute command
    execvp(command->argv[0], command->argv);

    perror("myshell");
    _exit(EXIT_FAILURE);
}

void handle_command_parent(Command* command, sigset_t* old, int heredoc_fd, pid_t pid) {
    if (heredoc_fd != -1) {
        close(heredoc_fd);
    }

    if (command->is_background) {
        // Background process: print the PID and don't block waiting for it
        printf("[%d]\n", pid);
        fflush(stdout); // Ensure the output is printed immediately
        sigprocmask(SIG_SETMASK, old, nullptr);
    } else {
        // Foreground process: block and wait for completion
        int status = 0;
        pid_t terminated_pid = waitpid(pid, &status, 0);
        if (terminated_pid == -1) {
            sigprocmask(SIG_SETMASK, old, nullptr);
            return;
        }

        sigprocmask(SIG_SETMASK, old, nullptr);
        
        if (WIFSIGNALED(status)) {
            // Child was abnormally terminated by a signal
            int signal_num = WTERMSIG(status);
            printf("[Parent] Child %d was killed by signal: %d\n", terminated_pid, signal_num);
            return;
        }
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
            handle_command_child(command, &old, heredoc_fd);
        } else if(pid > 0) {  
            handle_command_parent(command, &old, heredoc_fd, pid);
            return 0;
        }
    }
    
    return 0;
}

// ************************PipeLine************************

int read_pipeline_heredocs(Pipeline* pipeline, int* heredoc_fds) {
    // read all heredocs first, in the parent, before forking anything
    for (int i = 0; i < pipeline->command_count; ++i) {
        heredoc_fds[i] = -1;
    }

    for (int i = 0; i < pipeline->command_count; ++i) {
        if (pipeline->commands[i].heredoc_delimiter != nullptr) {
            heredoc_fds[i] = read_heredoc(pipeline->commands[i].heredoc_delimiter);
            if (heredoc_fds[i] == -1) {
                close_heredocs(heredoc_fds, pipeline->command_count);
                return 1;   // Ctrl+C / Ctrl+D / error - don't run the pipeline
            }
        }
    }

    return 0;
}

bool create_pipeline_pipes(Pipeline* pipeline, int* heredoc_fds, int* pipe_fds, int num_pipes) {
    // create all pipes
    for (int i = 0; i < num_pipes; i++) {
        if (pipe(pipe_fds + i * 2) < 0) {
            perror("myshell: pipe failed");
            for (int j = 0; j < i * 2; j++) close(pipe_fds[j]);
            close_heredocs(heredoc_fds, pipeline->command_count);
            return false;
        }
    }

    return true;
}

void setup_pipeline_input(Pipeline* pipeline, int i, int* heredoc_fds, int* pipe_fds) {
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
}

void setup_pipeline_output(Pipeline* pipeline, int i, int num_pipes, int* pipe_fds) {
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

}

void setup_child_signals(Pipeline* pipeline, int i) {
    if (pipeline->commands[i].is_background) {
        // If the command is to be run in the background, we can ignore SIGINT
        signal(SIGINT, SIG_IGN);
    } else {
        // For foreground processes, restore the default behavior for SIGINT
        signal(SIGINT, SIG_DFL);
    }
}

void close_pipeline_fds(int* pipe_fds, int num_pipes, int* heredoc_fds, int command_count) {
    // close all pipes' file descriptors
    for (int j = 0; j < 2 * num_pipes; j++) {
        close(pipe_fds[j]);
    }

    close_heredocs(heredoc_fds, command_count);
}

void execute_pipeline_command(Command* command) {
    // run the commands
    if(is_buitlin(command->argv[0])) {
        int code = execute_builtin(&command->argv[0]);
        fflush(stdout);
        _exit(code == 99 ? 0 : code);
    } else {
        execvp(command->argv[0], command->argv);
        perror("myshell: exec error");
        _exit(EXIT_FAILURE);
    }
}

void handle_pipeline_parent(Pipeline* pipeline, pid_t* pids, int started) {
    if (pipeline->is_background) {
        // Background process: print the PID and don't block waiting for it
        if(started > 0) {
            printf("[%d]\n", pids[0]);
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
    int *heredoc_fds = malloc(sizeof(int) * pipeline->command_count);
    if (!heredoc_fds)
        return -1;

    if(read_pipeline_heredocs(pipeline, heredoc_fds)) {
        free(heredoc_fds);
        return 0;
    }

    int num_pipes = pipeline->command_count - 1;
    pid_t *pids = calloc(pipeline->command_count, sizeof(pid_t));
    if (!pids) {
        return -1;
    }
    // Allocate memory for all pipe file descriptors
    int *pipe_fds = malloc(2 * num_pipes * sizeof(int));
    if (pipe_fds == NULL) {
        perror("malloc failed");
        exit(EXIT_FAILURE);
    }
    if(!pipe_fds) {
        free(pids);
        return -1;
    }

    if(!create_pipeline_pipes(pipeline, heredoc_fds, pipe_fds, num_pipes)) {
        free(heredoc_fds);
        return 0;
    }

    int started = 0;
    pid_t pid;
    for (int i = 0; i < pipeline->command_count; ++i)
    {
        pid = fork();
        if(pid < 0) {
            perror("myshell: fork failed");
            break;
        }
        else if (pid == 0) {  
            setup_pipeline_input(pipeline, i, heredoc_fds, pipe_fds);
            setup_pipeline_output(pipeline, i, num_pipes, pipe_fds);
            setup_child_signals(pipeline, i);

            close_pipeline_fds(pipe_fds, num_pipes, heredoc_fds, pipeline->command_count);

            execute_pipeline_command(&pipeline->commands[i]);
        } else {
            pids[started++] = pid;
        }
    }

    
    close_pipeline_fds(pipe_fds, num_pipes, heredoc_fds, pipeline->command_count);

    handle_pipeline_parent(pipeline, pids, started);


    free(heredoc_fds);
    free(pids);
    free(pipe_fds);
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