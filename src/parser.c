#include "parser.h"

char history[100][MAX_INPUT_SIZE];
int history_count = 0;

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

