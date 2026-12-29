#include "tokenizer.h"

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
