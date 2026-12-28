#include "../include/parser.h"

struct termios orig_termios;

char history[100][MAX_INPUT_SIZE];
int history_count = 0;

// Function to determine the type of quotes surrounding a character in a string
// 0 - No quotes, 1 - Single quotes, 2 - Double quotes, 3 - escaped character
int quotes_type(char* str, int char_index) {
    if(char_index < 0 || char_index >= strlen(str)) {
        return -1; // Out of bounds
    }

    int index = 0;
    char current_quote = '\0'; // No quote initially
    int quote_index = -1; // Index of the opening quote
    while (str[index] != '\0' && index <= char_index) {
        if(str[index] == '\\' && str[index + 1] != '\0') {
            if(char_index == index + 1) {
                return 3; // escaped character
            }
            // Skip the next character since it's escaped
            index += 2;
            continue;
        }
        if(str[index] == '\'' || str[index] == '"') {
            current_quote = str[index];
            quote_index = index;
            while (str[index] != '\0') {
                if(current_quote == '"' && str[index] == '\\' &&
                   (str[index + 1] == '"' || str[index + 1] == '\\' || str[index + 1] == '$')) {
                    if(index == char_index) return 2;       // the backslash itself
                    if(index + 1 == char_index) return 3;   // the escaped character
                    index += 2;
                    continue;
                }

                if(index == char_index) {
                    return (current_quote == '"') ? 2 : 1;  // double / single quotes
                }
                if(str[index] == current_quote && index != quote_index) {
                    break; // Found the closing quote
                }
                ++index;
                
            }
            current_quote = '\0'; // Reset quote type after closing
        }
        ++index;
    }

    return 0;
}

bool has_unclosed_quote(char* str) {
    int i = 0;
    char current_quote = '\0';

    while (str[i] != '\0') {
        if(str[i] == '\\' && str[i + 1] != '\0' && (current_quote == '"' || current_quote == '\0')) {
            i += 2;
            continue;
        }
        if(str[i] == '\'' || str[i] == '"') {
            if(current_quote == '\0') {
                current_quote = str[i];
            } else if(current_quote == str[i]) {
                current_quote = '\0';
            }
        }
        ++i;
    }

    return current_quote != '\0';
}

void remove_extra_spaces(char *str) {
    char* str_copy = strdup(str);

    int i = 0; // Pointer to read the original string
    int j = 0; // Pointer to write the cleaned string

    // 1. Skip leading spaces - only if they are safe
    while (str_copy[i] == ' ' && quotes_type(str_copy, i) != 0) {
        i++;
    }

    // 2. Process characters and intermediate spaces
    while (str_copy[i] != '\0') {
        // Replace tabs with spaces if they are not safe
        if(str_copy[i] == '\t' && quotes_type(str_copy, i) == 0) {
            str_copy[i] = ' ';
        }

        // Copy characters - only if they are not spaces or they are safe
        if (str_copy[i] != ' ' || quotes_type(str_copy, i) != 0) {
            // Copy non-space characters
            str_copy[j++] = str_copy[i++];
        } else {
            // When a space or unsafe is hit, keep the unsafe spaces
            str_copy[j++] = ' ';
            // Skip all subsequent consecutive unsafe spaces
            while ((str_copy[i] == ' ' || str_copy[i] == '\t') && quotes_type(str_copy, i) == 0) {
                ++i;
            }
        }
    }

    // 3. Remove trailing space if it exists and is not safe
    if (j > 0 && str_copy[j - 1] == ' ' && quotes_type(str_copy, j - 1) == 0) {
        str_copy[j - 1] = '\0';
    } else {
        str_copy[j] = '\0'; // Null-terminate the string
    }

    // Copy the cleaned string back to the original string
    strcpy(str, str_copy);
    free(str_copy);
}

int count_number_of_commands(const char* str) {
    int i = 0;
    int count = 0;

    while(str[i] != '\0') {
        if(str[i] == ' ' && quotes_type(str, i) == 0) {
            ++count;
        }

        ++i;
    }

    return count+1;
}

int count_number_of_pipelines(const char* str) {
    int count = 0;
    int i = 0;

    while(str[i] != '\0') {
        if(str[i] == '|' && quotes_type(str, i) == 0) {
            ++count;
        }

        ++i;
    }

    return count;
    
}

int count_number_of_background_jobs(const char* str) {
    int count = 0;
    int i = 0;

    while(str[i] != '\0') {
        if(str[i] == '&' && quotes_type(str, i) == 0) {
            ++count;
        }

        ++i;
    }

    return count;
    
}

bool is_operator(char* str) {
    return (
        !strcmp(str, ">") ||
        !strcmp(str, ">>") ||
        !strcmp(str, "<") ||
        !strcmp(str, "<<") ||
        !strcmp(str, "&")
    );
}

int check_for_redirect(Command* command) {
    for (int i = 0; i < command->argc; ++i)
    {
        // check for output redirection
        if(!strcmp(command->argv[i], ">") && !command->arg_quoted[i]) {
            //check if file exists
            if(i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing file name after '>'\n");
                return -1;
            }
            //clear previous file
            if(command->output_filename) {
                free(command->output_filename);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            //set the new file
            command->output_filename = strdup(command->argv[i + 1]);
            if(!command->output_filename) {
                return -1;
            }

            //set append as false
            command->append_output = false;

            //remove > and filename from the argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            //remove > and filename from the argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }
            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }
            
            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if(!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if(i >= command->argc) {
                break;
            }
            --i;
        }

        // check for output redirection
        else if(!strcmp(command->argv[i], "<") && !command->arg_quoted[i]) {
            //check if file exists
            if(i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing file name after '<'\n");
                return -1;
            }
            //clear previous file
            if(command->input_filename) {
                free(command->input_filename);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            //set the new file
            command->input_filename = strdup(command->argv[i + 1]);
            if(!command->input_filename) {
                return -1;
            }

            //remove < and filename from the argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            //remove > and filename from the argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }

            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }

            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if(!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if(i >= command->argc) {
                break;
            }
            --i;
        }

        // check for output - append redirection
        else if(!strcmp(command->argv[i], ">>") && !command->arg_quoted[i]) {
            //check if file exists
            if(i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing file name after '>>'\n");
                return -1;
            }
            //clear previous file
            if(command->output_filename) {
                free(command->output_filename);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            //set the new file
            command->output_filename = strdup(command->argv[i + 1]);
            if(!command->output_filename) {
                return -1;
            }

            //set append as true
            command->append_output = true;

            //remove >> and filename from the argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            //remove > and filename from the argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }

            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }
            
            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if(!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if(i >= command->argc) {
                break;
            }
            --i;
        }

        // check for input - heredoc redirection
        else if(!strcmp(command->argv[i], "<<") && !command->arg_quoted[i]) {
            if (i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing delimiter after '<<'\n");
                return -1;
            }

            // Clear previous delimiter if exists
            if (command->heredoc_delimiter) {
                free(command->heredoc_delimiter);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            // Set the new delimiter and clean any hidden \r, \n, or spaces
            command->heredoc_delimiter = strdup(command->argv[i + 1]);
            if (!command->heredoc_delimiter) {
                return -1;
            }

            int delim_len = strlen(command->heredoc_delimiter);
            while (delim_len > 0 && (command->heredoc_delimiter[delim_len - 1] == '\n' || 
                                     command->heredoc_delimiter[delim_len - 1] == '\r' || 
                                     command->heredoc_delimiter[delim_len - 1] == ' ' || 
                                     command->heredoc_delimiter[delim_len - 1] == '\t')) {
                command->heredoc_delimiter[delim_len - 1] = '\0';
                delim_len--;
            }

            // Remove << and the delimiter from argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            // Remove << and the delimiter from argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }

            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }

            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if (!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if (i >= command->argc) {
                break;
            }
            --i;
        }
    }

    return 0;
}

bool end_buffer(char* buf, Command* command, int arg_count, bool quoted) {
    buf[strlen(buf)] = '\0';
    command->argv[arg_count] = malloc(strlen(buf) + 1);
    strncpy(command->argv[arg_count], buf, strlen(buf));
    command->argv[arg_count][strlen(buf)] = '\0';
    if(!command->argv[arg_count]) {
        return false;
    }

    command->arg_quoted[arg_count] = quoted;
    return true;
}

Command parse_command(char* str) {    
    // create command obj
    Command command = {0};

    // initialize command
    if(!init_command(&command, str)) {
        return command;
    }

    int current_quote = 0;
    bool in_arg = false;
    bool quoted = false;
    int buf_size = strlen(str) + 1;
    char* buffer = (char*) malloc(buf_size);
    if(!buffer) {
        clear_command(&command);
        return command;
    }
    buffer[0] = '\0';
    int buf_index = 0;
    int arg_count = 0;

    int end_index = 0;

    while(str[end_index] != '\0') {
        if(current_quote == 0) {
            if(str[end_index] == ' ') {
                if(in_arg) {
                    if(!end_buffer(buffer, &command, arg_count, quoted)) {
                        clear_command(&command);
                        free(buffer);
                        return command;
                    }
                    ++arg_count;
                    quoted = false;
                    in_arg = false;
                    memset(buffer, 0, strlen(str)); 
                    buf_index = 0;
                }
            } else if((str[end_index] == '"' || str[end_index] == '\'')) {
                current_quote = quotes_type(str, end_index);
                in_arg = true;
                quoted = true;
            } else if(str[end_index] == '\\' && str[end_index+1] != '\0') {
                buffer[buf_index] = str[end_index + 1];
                buffer[++buf_index] = '\0';
                in_arg = true;
                quoted = true;
                ++end_index;
            } else if(str[end_index] == '$') {
                int len = 1;
                while(str[end_index + len] != ' ' && str[end_index + len] != '$' && str[end_index + len] != '/' && str[end_index + len] != '}' && !quotes_type(str, end_index + len)) {
                    ++len;
                }
                --len;

                if(len) {
                    // Get the name of the var
                    char* env_var_name;

                    if(str[end_index + 1] == '{') { 
                        if(str[end_index + 1 + len] == '}') {
                            ++len;
                            env_var_name = strndup(str + end_index + 2, len-2);
                        }
                    } else {
                        env_var_name = strndup(str + end_index + 1, len);
                    }

                    if(!env_var_name) {
                        clear_command(&command);
                        free(buffer);
                        return command;
                    }

                    // Get the value
                    char* env_var_value = getenv(env_var_name);
                    free(env_var_name);
                    if (env_var_value) {
                        in_arg = true;
                        if((int)strlen(env_var_value) > len) {
                            char *temp = realloc(buffer, buf_size + len);
                            if (temp == nullptr) {
                                clear_command(&command);
                                free(buffer);
                                return command;
                            } else {
                                buffer = temp;
                                buf_size += len;
                            }
                        }
                        strcpy(buffer + buf_index, env_var_value);
                        buf_index += strlen(env_var_value);
                    }

                    end_index += len;
                    quoted = true;
                } else {
                    buffer[buf_index++] = '$';
                    in_arg = true;
                }

            } else {
                buffer[buf_index] = str[end_index];
                buffer[++buf_index] = '\0';
                in_arg = true;
            } 
        } else if(current_quote == 1) {
            if(str[end_index] == '\'') {
                current_quote = 0;
            } else {
                buffer[buf_index] = str[end_index];
                buffer[++buf_index] = '\0';
            }
        } else if(current_quote == 2) {
            if(str[end_index] == '"') {
                current_quote = 0;
            } else {
                if(str[end_index] == '\\' && str[end_index+1] != '\0') {
                    if(str[end_index+1] != '\\' && str[end_index+1] != '"' && str[end_index+1] != '$') {
                        buffer[buf_index] = str[end_index];
                        buffer[++buf_index] = '\0';
                    }
                    buffer[buf_index] = str[end_index + 1];
                    buffer[++buf_index] = '\0';
                    ++end_index;
                } else if(str[end_index] == '$') {
                    in_arg = true;

                    int len = 1;
                    while(str[end_index + len] != '}' && str[end_index + len] != ' ' && str[end_index + len] != '$' && str[end_index + len] != '"' && str[end_index + len] != '\'' && str[end_index + len] != '\\' && str[end_index + len] != '/') {
                        ++len;
                    }
                    --len;

                    if(len) {
                        // Get the name of the var
                        char* env_var_name;

                        if(str[end_index + 1] == '{') { 
                            if(str[end_index + 1 + len] == '}') {
                                ++len;
                                env_var_name = strndup(str + end_index + 2, len-2);
                            }
                        } else {
                            env_var_name = strndup(str + end_index + 1, len);
                        }

                        if(!env_var_name) {
                            clear_command(&command);
                            free(buffer);
                            return command;
                        }

                        // Get the value
                        char* env_var_value = getenv(env_var_name);
                        free(env_var_name);
                        if (env_var_value) {
                            if((int)strlen(env_var_value) > len) {
                                char *temp = realloc(buffer, buf_size + len);
                                if (temp == nullptr) {
                                    clear_command(&command);
                                    free(buffer);
                                    return command;
                                } else {
                                    buffer = temp;
                                    buf_size += len;
                                }
                            }
                            strcpy(buffer + buf_index, env_var_value);
                            buf_index += strlen(env_var_value);
                        }

                        end_index += len;
                        quoted = true;
                    } else {
                        buffer[buf_index++] = '$';
                    }

                } else {
                    buffer[buf_index] = str[end_index];
                    buffer[++buf_index] = '\0';
                }
            }
        }

        ++end_index;
    }

    if(in_arg) {
        if(!end_buffer(buffer, &command, arg_count, quoted)) {
            clear_command(&command);
            free(buffer);
            return command;
        }
        ++arg_count;
        quoted = false;
        in_arg = false;
    }
    free(buffer);
    command.argc = arg_count;
    
    return command;
}

// Helper function to finalize command parsing and check for validity
static bool finish_command(Command* cmd, bool is_background) {
    if (cmd->argc == 0 || cmd->argv == nullptr || cmd->argv[0] == nullptr || cmd->argv[0][0] == '\0') {
        fprintf(stderr, "myshell: syntax error: missing command\n");
        return false;
    }
    if (is_background) cmd->is_background = true;
    if (check_for_redirect(cmd) != 0) return false;
    return true;
}

Pipeline parse_pipeline(char *str, bool is_background) {
    // create pipeline obj
    Pipeline pipeline = {0};
    
    //initialize pipeline
    init_pipeline(&pipeline, is_background, str);

    int start_index = 0;
    int cmd_idx = 0;
    int i = 0;

    while (str[i] != '\0') {
        if (str[i] == '|' && quotes_type(str, i) == 0) {
            // get sub string until |
            int len = i - start_index;
            char *sub_cmd_str = (char*)malloc(len + 1);
            strncpy(sub_cmd_str, str + start_index, len);
            sub_cmd_str[len] = '\0';

            //remove extra spaces - around the pipe line
            remove_extra_spaces(sub_cmd_str);
            
            // parse the current command
            pipeline.commands[cmd_idx] = parse_command(sub_cmd_str);
            // check if the command is valid
            if (!finish_command(&pipeline.commands[cmd_idx], is_background)) {
                free(sub_cmd_str);
                clear_pipeline(&pipeline);
                return pipeline;
            }
            if(is_background) {
                pipeline.commands[cmd_idx].is_background = true;
            }

            int code_redirect = check_for_redirect(&pipeline.commands[cmd_idx]); // check for redirects
            if(code_redirect != 0) {
                clear_pipeline(&pipeline);
                return pipeline;
            }
            
            free(sub_cmd_str);
            cmd_idx++;
            start_index = i + 1;
        }
        i++;
    }

    // handle the last command
    int len = i - start_index;
    char *sub_cmd_str = (char*)malloc(len + 1);
    strncpy(sub_cmd_str, str + start_index, len);
    sub_cmd_str[len] = '\0';
    
    remove_extra_spaces(sub_cmd_str);
    pipeline.commands[cmd_idx] = parse_command(sub_cmd_str);
    if (!finish_command(&pipeline.commands[cmd_idx], is_background)) {
        free(sub_cmd_str);
        clear_pipeline(&pipeline);
        return pipeline;
    }

    check_for_redirect(&pipeline.commands[cmd_idx]);
    
    free(sub_cmd_str);
    

    return pipeline;
}

BackgroundJob parse_background_job(char *str) {
    // create background job obj
    BackgroundJob bg_job = {0};

    //initialize bg job
    init_background_job(&bg_job, str);

    int start_index = 0;
    int background_job_idx = 0;
    int i = 0;

    while (str[i] != '\0') {
        if (str[i] == '&' && quotes_type(str, i) == 0) {
            // get sub string until &
            int len = i - start_index;
            char *sub_cmd_str = (char*)malloc(len + 1);
            strncpy(sub_cmd_str, str + start_index, len);
            sub_cmd_str[len] = '\0';

            //remove extra spaces - around the background job
            remove_extra_spaces(sub_cmd_str);

            if (strlen(sub_cmd_str) == 0) {
                free(sub_cmd_str);
                start_index = i + 1;
                i++;
                continue;
            }

            // parse the current background job
            bg_job.pipelines[background_job_idx].is_background = true;
            bg_job.pipelines[background_job_idx] = parse_pipeline(sub_cmd_str, true);
            free(sub_cmd_str);

            // parse_pipeline leaves command_count == 0 after a syntax error
            if (bg_job.pipelines[background_job_idx].command_count == 0) {
                bg_job.has_syntax_error = true;
                return bg_job;
            }

            ++background_job_idx;
            start_index = i + 1;
        }
        ++i;
    }
    

    if(i > start_index) {
        // handle the last background job
        int len = i - start_index;
        char *sub_cmd_str = (char*)malloc(len + 1);
        strncpy(sub_cmd_str, str + start_index, len);
        sub_cmd_str[len] = '\0';

        remove_extra_spaces(sub_cmd_str);
        bg_job.pipelines[background_job_idx] = parse_pipeline(sub_cmd_str, false);
        free(sub_cmd_str);


        if (bg_job.pipelines[background_job_idx].command_count == 0) {
            bg_job.has_syntax_error = true;
        }
    }
    
    return bg_job;
}

// Restores the terminal to its default "cooked" state
void disableRawMode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

// Configures the terminal into raw mode
void enableRawMode() {
    // Get current terminal attributes
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        perror("tcgetattr");
        exit(1);
    }

    // Register clean-up function to restore settings on exit
    static bool atexit_registered = false;
    if (!atexit_registered) {
        atexit(disableRawMode);
        atexit_registered = true;
    }

    struct termios raw = orig_termios;

    /*
     * Input Flags (c_iflag):
     * BRKINT: Turn off break condition triggering SIGINT
     * ICRNL: Stop translating Carriage Return (\r) to Newline (\n)
     * INPCK: Disable parity checking
     * ISTRIP: Disable stripping the 8th bit of characters
     * IXON: Disable software flow control (Ctrl-S / Ctrl-Q)
     */
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);


    /*
     * Control Flags (c_cflag):
     * CS8: Set character size to 8 bits per byte
     */
    raw.c_cflag |= (CS8);

    /*
     * Local Flags (c_lflag):
     * ECHO: Turn off echoing of typed characters
     * ICANON: Turn off canonical (line-by-line) mode
     * IEXTEN: Disable extended input processing (Ctrl-V)
     * ISIG: Disable signal characters (Ctrl-C to SIGINT, Ctrl-Z to SIGTSTP)
     */
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

    /*
     * Control Characters (c_cc):
     * VMIN: Minimum number of bytes needed before read() can return
     * VTIME: Maximum time to wait before read() returns (in tenths of a second)
     */
    raw.c_cc[VMIN] = 1;  // Read returns as soon as 1 byte is available
    raw.c_cc[VTIME] = 0; // No timeout

    // Apply the changes immediately using TCSAFLUSH
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        perror("tcsetattr");
        exit(1);
    }
}

void shift_right(char *str, size_t index) {
    size_t len = strlen(str);
    
    // Ensure the index is within the string's bounds
    if (index >= len) return;

    // Shift everything from 'index' to the end (including '\0') right by 1
    // Number of bytes to move = (len - index) + 1 for the null terminator
    memmove(str + index + 1, str + index, len - index + 1);
}

void shift_left(char *str, size_t index) {
    size_t len = strlen(str);

    // Ensure the index is within the string's bounds
    if (index >= len) return;

    // Shift everything after 'index' one position to the left
    // Including the null terminator
    memmove(str + index, str + index + 1, len - index);
}

void remove_escape_space(char* str) {
    for (int i = 0; i < strlen(str); ++i)
    {
        if(str[i] == '\\' && str[i+1] == ' ') {
            shift_left(str, i);
        }
    }
    
}

char* add_escape_space(const char* src, int quote_type) {
    char* dest = nullptr;
    if(quote_type == 0) {
        // change ' ' to "\ "
        int space_count = 0;
        for (int i = 0; i < (int)strlen(src); ++i)
        {
            if(src[i] == ' ') ++space_count;
        }
        
        dest = (char*)malloc(strlen(src) + space_count + 1);
        if(!dest) {
            return nullptr;
        }
        strcpy(dest, src);

        for (int i = 0; i < (int)strlen(src); ++i)
        {
            if(src[i] == ' ') {
                shift_right(dest, i);
                dest[i] = '\\';
            }
        }
        dest[strlen(src) + space_count] = '\0';
    } else {
        dest = (char*)malloc(strlen(src) + 2);
        if(!dest) {
            return nullptr;
        }
        strcpy(dest, src);

        if(quote_type == 1) {
            dest[strlen(src)] = '\'';
        } else if(quote_type == 2) {
            dest[strlen(src)] = '"';
        }
        dest[strlen(src) + 1] = '\0';
    }

    return dest;
}

// Handle tab autocomplete
AutocompleteResult* handleTabAutocomplete(char* input, int cursor_index) {
    AutocompleteResult* auto_complete_result = calloc(1, sizeof(AutocompleteResult));
    if (auto_complete_result == nullptr) return nullptr;

    auto_complete_result->count = 0;
    auto_complete_result->input_word_length = 0;
    auto_complete_result->matches = nullptr;

    // check if this is the first word
    bool is_first_command = true;
    int quote_type = 0;
    int i;

    for (i = cursor_index - 1; i >= 0; --i)
    {
        if(input[i] == ' ' && !quotes_type(input, i) && (i == 0 || input[i-1] != '\\')) {
            is_first_command = false;
            break;
        }
    }

    // copy the last word into a variable
    int length = cursor_index - i;
    if(i == -1) {
        --length;
    } else if(input[i + 1] == '"' || input[i + 1] == '\'') {
        ++i;
        quote_type = quotes_type(input, i);
    }

    char* command = (char*)calloc(length + 1, sizeof(char));
    memcpy(command, input + i + 1, length);

    // search for slash
    int slash_index;
    for (slash_index = length - 1; slash_index >= 0; --slash_index)
    {
        if(command[slash_index] == '/') {
            break;
        }
    }

    char* word;
    char* dir;
    if(slash_index == -1) {
        // current directory - dest

        // copy the last word into a variable
        word = (char*)calloc(length + 1, sizeof(char));
        memcpy(word, command, length);

        // copy the dest to dir
        dir = (char*)calloc(strlen(dest) + 1, sizeof(char));
        memcpy(dir, dest, strlen(dest));
    } else {
        // copy the last word into a variable
        word = (char*)calloc(length - slash_index + 1, sizeof(char));
        memcpy(word, command + slash_index + 1, length - slash_index);

        // copy the directory
        size_t dir_len = (slash_index == 0) ? 1 : (size_t)slash_index;
        dir = (char*)calloc(dir_len + 1, sizeof(char));
        memcpy(dir, command, dir_len);

        remove_escape_space(dir);
        remove_escape_space(word);
    }
    free(command);

    auto_complete_result->input_word_length = strlen(word);

    if(!is_first_command || slash_index != -1) {
        // open the directory and read from it
        DIR* pdir = opendir(dir);

        if(pdir == nullptr) {
            free(dir);
            free(word);
            freeAutocompleteResult(auto_complete_result);
            return nullptr;
        }

        struct dirent *entry;
        // search for auto complete options in the directory
        while ((entry = readdir(pdir)) != NULL) {
            if(!strncmp(entry->d_name, word, strlen(word))) {
                if (already_matched(auto_complete_result, entry->d_name)) {
                    continue;
                }

                char* final_name = add_escape_space(entry->d_name, quote_type);
                if(final_name == nullptr) {
                    free(dir);
                    free(word);
                    freeAutocompleteResult(auto_complete_result);
                    return nullptr;
                }                

                //add the current suffix to the matched autocomplete results
                char** temp = realloc(auto_complete_result->matches, (auto_complete_result->count + 1) * sizeof(char*));
                if (temp == nullptr) {
                    free(dir);
                    free(word);
                    free(final_name);
                    freeAutocompleteResult(auto_complete_result);
                    return nullptr;
                } else {
                    auto_complete_result->matches = temp;
                    auto_complete_result->matches[auto_complete_result->count] = final_name;
                    ++auto_complete_result->count;
                }
            }

        }
        
        closedir(pdir);
    } else {
        const char* path_env = getenv("PATH");
        char* path = path_env ? strdup(path_env) : nullptr;;
        if(!path) {
            free(dir);
            free(word);
            freeAutocompleteResult(auto_complete_result);
            return nullptr;
        }
        int num_of_dirs = 1;

        //get all directories in the PATH variable
        for (size_t i = 0; i < strlen(path); ++i)
        {
            if(path[i] == ':') {
                ++num_of_dirs;
            }
        }

        char** dirs = calloc(num_of_dirs, sizeof(char*));
        if(!dirs) {
            free(path);
            free(dir);
            free(word);
            freeAutocompleteResult(auto_complete_result);
            return nullptr;
        }
        int dir_index = 0;
        int start_index = 0;
        size_t i;
        for (i = 0; i < strlen(path); ++i)
        {
            if(path[i] == ':') {
                int length = i - start_index;
                dirs[dir_index] = (char*)malloc(length + 1);
                if(!dirs[dir_index]) {
                    free(path);
                    freeAutocompleteResult(auto_complete_result);
                    return nullptr;
                }

                memcpy(dirs[dir_index], path + start_index, length);

                dirs[dir_index][length] = '\0';

                start_index = i + 1;
                ++dir_index;
            }
        }
        // handle last dir
        int length = i - start_index;
        dirs[dir_index] = (char*)malloc(length + 1);
        if(!dirs[dir_index]) {
            free(path);
            freeAutocompleteResult(auto_complete_result);
            return nullptr;
        }

        memcpy(dirs[dir_index], path + start_index, length);

        dirs[dir_index][length] = '\0';



        for (int i = 0; i < num_of_dirs; ++i)
        {
            // open the directory and read from it
            DIR* pdir = opendir(dirs[i]);

            if(pdir == nullptr) {
                free(dirs[i]);
                dirs[i] = NULL;
                continue;
            }

            struct dirent *entry;
            // search for auto complete options in the directory
            while ((entry = readdir(pdir)) != NULL) {
                if(!strncmp(entry->d_name, word, strlen(word))) {
                    char* full_path = malloc(strlen(entry->d_name) + strlen(dirs[i]) + 2);
                    if(!full_path) {
                        closedir(pdir);
                        for (int j = i; j < num_of_dirs; ++j)
                        {
                            if (dirs[j] != NULL) {
                                free(dirs[j]);
                                dirs[j] = NULL;
                            }
                        }
                        free(word);
                        free(dirs);
                        free(path);
                        freeAutocompleteResult(auto_complete_result);
                        return nullptr;
                    }

                    snprintf(full_path, strlen(dirs[i]) + strlen(entry->d_name) + 2, "%s/%s", dirs[i], entry->d_name);

                    if(access(full_path, X_OK)) {
                        free(full_path);
                        continue; // skip this path if not executable
                    }

                    free(full_path);

                    if (already_matched(auto_complete_result, entry->d_name)) {
                        continue;
                    }


                    char* final_name = add_escape_space(entry->d_name, quote_type);
                    if(final_name == nullptr) {
                        free(dir);
                        free(word);
                        freeAutocompleteResult(auto_complete_result);
                        return nullptr;
                    }

                    //add the current suffix to the matched autocomplete results
                    char** temp = realloc(auto_complete_result->matches, (auto_complete_result->count + 1) * sizeof(char*));
                    if (temp == nullptr) {
                        free(word);
                        free(final_name);
                        freeAutocompleteResult(auto_complete_result);
                        return nullptr;
                    } else {
                        auto_complete_result->matches = temp;
                        auto_complete_result->matches[auto_complete_result->count] = final_name;
                        ++auto_complete_result->count;
                    }
                }

            }

            free(dirs[i]);
            closedir(pdir);
        }

        free(dirs);
        free(path);
    }

    free(dir);
    free(word);

    // sort the matches alphabetically
    if (auto_complete_result->count > 1) {
        qsort(auto_complete_result->matches, auto_complete_result->count,
            sizeof(char*), cmp_str);
    }
    return auto_complete_result;
}

// Wait for commands
// true - for normal commands
// false - for interruption - stop shell
bool read_user_input() {
    //start the shell
    getcwd(dest, sizeof(dest));
    printf("myshell:%s$ ", dest);
    fflush(stdout);

    // Enable raw mode for better input handling
    enableRawMode();

    //get the input commands
    char input[MAX_INPUT_SIZE];
    char c;

    int history_index = history_count; // Start at the end of the history
    int cursor_index = 0; // Track the current cursor position in the input buffer
    int len = 0;

    while (1) {
        // Read character directly from raw stdin file descriptor
        if (read(STDIN_FILENO, &c, 1) == -1) {
            perror("read\n");
            fflush(stderr);
            return false;
        }

        // Check if the character is end of line or return
        if (c == '\r' || c == '\n') {
            disableRawMode();
            printf("\n");
            fflush(stdout);
            input[len] = '\0';
            break;
        } else if(c == '\t') {
            AutocompleteResult* completion = handleTabAutocomplete(input, cursor_index);
            if(completion != nullptr) {
                if(completion->count == 1) {
                    char* completion_text = completion->matches[0] + completion->input_word_length + count_escape_spaces(completion->matches[0], completion->input_word_length);
                    int comp_len = strlen(completion_text);
                    
                    // making sure there is still place in the buffer
                    if (len + comp_len < MAX_INPUT_SIZE - 1) {
                        // move the rest of the text to the right
                        memmove(&input[cursor_index + comp_len], &input[cursor_index], len - cursor_index);
                        
                        // copy the completion to its place
                        memcpy(&input[cursor_index], completion_text, comp_len);
                        
                        // update cursor length and position
                        len += comp_len;
                        cursor_index += comp_len;
                        input[len] = '\0';

                        // clear the line and print again
                        printf("\33[2K\r");
                        printf("myshell:%s$ %s", dest, input);
                        
                        // move the cursor to its position
                        for (int j = 0; j < len - cursor_index; j++) {
                            printf("\033[D");
                        }
                        fflush(stdout);
                    }
                } else if(completion->count > 1) {
                    printf("\r");

                    if (completion->count > 50) {
                        printf("\r\nDisplay all %d possibilities? (y or n) ", completion->count);
                        fflush(stdout);
                        char ans = 0;
                        read(STDIN_FILENO, &ans, 1);
                        if (ans != 'y' && ans != 'Y') {
                            printf("\r\nmyshell:%s$ %s", dest, input);
                            for (int j = 0; j < len - cursor_index; j++) printf("\033[D");
                            fflush(stdout);
                            freeAutocompleteResult(completion);
                            continue;
                        }
                    }

                    printf("\r\n");

                    int max_word_length = 0;
                    for (int j = 0; j < completion->count; j++) {
                        int wl = strlen(completion->matches[j]);
                        if (wl > max_word_length) max_word_length = wl;
                    }
                    max_word_length += 2;

                    int num_columns = 4;
                    struct winsize w;
                    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) {
                        num_columns = w.ws_col / max_word_length;
                        if (num_columns < 1) num_columns = 1;
                    }

                    for (int j = 0; j < completion->count; j++) {
                        printf("%-*s", max_word_length, completion->matches[j]);
                        // end the row after the last column (or the last item)
                        if ((j + 1) % num_columns == 0 || j == completion->count - 1) {
                            printf("\r\n");
                        }
                    }

                    // reprint the prompt and the user's input
                    printf("myshell:%s$ %s", dest, input);
                    for (int j = 0; j < len - cursor_index; j++) {
                        printf("\033[D");
                    }
                    fflush(stdout);
                }
            }
            freeAutocompleteResult(completion);
            continue; // skip the rest of the loop
        }

        // Check if character is backspace
        if (c == 127) {
            if (cursor_index > 0) {
                memmove(&input[cursor_index - 1], &input[cursor_index], len - cursor_index); // Shift characters left
                --len;
                --cursor_index;
                input[len] = '\0';
                
                // Clear the current line and reprint the prompt and updated input
                printf("\33[2K\r");
                // Print the prompt and the updated input
                printf("myshell:%s$ %s", dest, input);
                // Move the cursor back to the correct position
                for (int i = 0; i < len - cursor_index; i++) {
                    printf("\033[D");
                }

                fflush(stdout);
            }
            continue; // Skip the rest of the loop to avoid incrementing index
        }

        // Check if the character is an arrow key or other special key (escape sequence)
        if (c == 27) {
            // check the next two characters to determine which key was pressed
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1 && read(STDIN_FILENO, &seq[1], 1) == 1) {
                if (seq[0] == '[') {
                    if (seq[1] == 'A') {
                        // arrow up
                        if (history_index > 0) {
                            // clear the current line
                            printf("\33[2K\r");
                            fflush(stdout);

                            --history_index;

                            // print the prompt and the command from history
                            printf("myshell:%s$ %s", dest, history[history_index]);
                            fflush(stdout);

                            // update the input buffer with the previous command
                            strncpy(input, history[history_index], MAX_INPUT_SIZE);
                            len = strlen(history[history_index]);
                            cursor_index = len;
                        }
                    } 
                    else if (seq[1] == 'B') {
                        if (history_index < history_count) {
                            ++history_index;
                            // if history_index is equal to history_count, it means we are at the end of the history and should show an empty line
                            const char* text = (history_index == history_count) ? "" : history[history_index];

                            // clear the current line and print the prompt with the new command
                            printf("\33[2K\r");
                            printf("myshell:%s$ %s", dest, text);
                            fflush(stdout);

                            strncpy(input, text, MAX_INPUT_SIZE - 1);
                            input[MAX_INPUT_SIZE - 1] = '\0';
                            len = strlen(input);
                            cursor_index = len;
                        }
                    }
                    else if (seq[1] == 'C') {
                        // arrow right
                        if (cursor_index < len) {
                            printf("\033[C"); // Move cursor right
                            fflush(stdout);
                            ++cursor_index;
                        }
                    } 
                    else if (seq[1] == 'D') {
                        // arrow left
                        if (cursor_index > 0) {
                            printf("\033[D"); // Move cursor left
                            fflush(stdout);
                            --cursor_index;
                        }
                    }
                    else if(seq[1] == '3') {
                        char tilde;
                        read(STDIN_FILENO, &tilde, 1); // read the ~
                        if (cursor_index < len) {
                            memmove(&input[cursor_index], &input[cursor_index + 1], len - cursor_index - 1);
                            --len;
                            input[len] = '\0';
                            
                            printf("\33[2K\r");
                            printf("myshell:%s$ %s", dest, input);
                            
                            for (int i = 0; i < len - cursor_index; i++) {
                                printf("\033[D");
                            }
                            fflush(stdout);
                        }
                    }
                }
            }

            continue; // Skip the rest of the loop to avoid adding escape sequences to input
        }

        // Check if the character is printable
        if (c >= 32 && c < 127) {
            if (len < MAX_INPUT_SIZE - 1) {
                // Insert the character at the current cursor position and shift the rest of the string to the right
                memmove(&input[cursor_index + 1], &input[cursor_index], len - cursor_index);
                input[cursor_index] = c;
                ++len;
                ++cursor_index;
                input[len] = '\0';

                // clear the current line and reprint the prompt and updated input
                printf("\33[2K\r");
                printf("myshell:%s$ %s", dest, input);
                // Move the cursor back to the correct position
                for (int i = 0; i < len - cursor_index; i++) {
                    printf("\033[D");
                }
                fflush(stdout);
            }
        }
    }
    
    // Replace any carriage return characters with newline characters to standardize the input
    input[strcspn(input, "\r")] = '\n';

    // Check if the input was too long and didn't fit into MAX_INPUT_SIZE
    if (strchr(input, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    } else {
        input[strcspn(input, "\n")] = '\0';
    }

    // Store the command in history if it's not empty
    if (input[0] != '\0') {
        if (history_count < 100) {
            strncpy(history[history_count], input, MAX_INPUT_SIZE);
            history[history_count][MAX_INPUT_SIZE - 1] = '\0';
            ++history_count;
        } else {
            for (int i = 1; i < 100; ++i) {
                strncpy(history[i - 1], history[i], MAX_INPUT_SIZE);
            }
            strncpy(history[99], input, MAX_INPUT_SIZE);
            history[99][MAX_INPUT_SIZE - 1] = '\0';
        }
    }

    // remove the extra spaces
    remove_extra_spaces(input);
    
    if (input[0] == '\0') {
        return true;
    }

    if (has_unclosed_quote(input)) {
        fprintf(stderr, "myshell: syntax error: unclosed quote\n");
        return true;
    }

    BackgroundJob bg_job = parse_background_job(input);

    if (bg_job.pipelines == nullptr) {
        clear_background_job(&bg_job);
        return false;
    }

    // a syntax error anywhere in the line cancels the whole line (like bash)
    if (bg_job.has_syntax_error) {
        clear_background_job(&bg_job);
        return true;
    }

    int code = execute_background_job(&bg_job);

    clear_background_job(&bg_job);

    switch (code)
    {
    case 0:
        return true;
    case -1:
        return false;
    case 99:
        printf("Bye!\n");
        return false;
    }

    return true;
}

