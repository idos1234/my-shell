#include "../include/tokenizer.h"

bool end_buffer(char* buf, Command* command, int arg_count, bool quoted) {
    command->argv[arg_count] = malloc(strlen(buf) + 1);
    if(!command->argv[arg_count]) {
        return false;
    }

    strcpy(command->argv[arg_count], buf);
    command->argv[arg_count][strlen(buf)] = '\0';

    if(!command->argv[arg_count]) {
        return false;
    }

    command->arg_quoted[arg_count] = quoted;

    return true;
}

int finalize_argument(char** buf, Command* command, int* arg_count, bool* quoted, bool* in_arg, int* buf_index, size_t len) {
    if(*in_arg) {
        if(!end_buffer(*buf, command, *arg_count, *quoted)) {
            return -1;
        }
        *arg_count += 1;
        *quoted = false;
        *in_arg = false;
        (*buf)[0] = '\0';
        *buf_index = 0;
    }

    return 0;
}

void handle_quotes(char* str, int* current_quote, int end_index, bool* quoted, bool* in_arg) {
    *current_quote = quotes_type(str, end_index);
    *in_arg = true;
    *quoted = true;
}

void handle_escape_character(char** buf, int* buf_index, char* str, int* end_index, bool* quoted, bool* in_arg) {
    (*buf)[*buf_index] = str[*end_index + 1];
    (*buf)[++(*buf_index)] = '\0';
    *in_arg = true;
    *quoted = true;
    ++(*end_index);
}

int handle_env_variable(char* str, char** buf, int* buf_size, int* buf_index, int* end_index, bool* quoted, bool* in_arg, bool in_quotes) {
    int len = 1;
    while(str[*end_index + len] != '\0' && str[*end_index + len] != ' ' && str[*end_index + len] != '$' && str[*end_index + len] != '/' && str[*end_index + len] != '}') {
        if(!in_quotes && !quotes_type(str, *end_index + len)) {
            ++len;
        } else if(in_quotes && str[*end_index + len] != '\'' && str[*end_index + len] != '\\' && str[*end_index + len] != '"') {
            ++len;
        } else {
            break;
        }
    }
    --len;

    if(len) {
        // Get the name of the var
        char* env_var_name;

        if(str[*end_index + 1] == '{') { 
            if(str[*end_index + 1 + len] == '}') {
                ++len;
                env_var_name = strndup(str + *end_index + 2, len-2);
            } else {
                env_var_name = strndup(str + *end_index + 1, len);
            }
        } else {
            env_var_name = strndup(str + *end_index + 1, len);
        }

        if(!env_var_name) {
            return -1;
        }

        // Get the value
        char* env_var_value = getenv(env_var_name);
        free(env_var_name);
        if (env_var_value) {
            *in_arg = true;
            if((int)strlen(env_var_value) > len) {
                char *temp = realloc(*buf, *buf_size + (int)strlen(env_var_value) - len + 1);
                if (temp == nullptr) {
                    return -1;
                } else {
                    *buf = temp;
                    *buf_size += (int)strlen(env_var_value) - len + 1;
                }
            }
            strcpy(*buf + *buf_index, env_var_value);
            *buf_index += strlen(env_var_value);
        }

        *end_index += len;
        *quoted = true;
    } else {
        (*buf)[(*buf_index)++] = '$';
        (*buf)[*buf_index] = '\0';
        *in_arg = true;
    }

    return 0;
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
                if(finalize_argument(&buffer, &command, &arg_count, &quoted, &in_arg, &buf_index, strlen(str)) == -1) {
                    clear_command(&command);
                    free(buffer);
                    return command;
                }
            } else if((str[end_index] == '"' || str[end_index] == '\'')) {
                handle_quotes(str, &current_quote, end_index, &quoted, &in_arg);
            } else if(str[end_index] == '\\' && str[end_index+1] != '\0') {
                handle_escape_character(&buffer, &buf_index, str, &end_index, &quoted, &in_arg);
            } else if(str[end_index] == '$') {
                if(handle_env_variable(str, &buffer, &buf_size, &buf_index, &end_index, &quoted, &in_arg, false) == -1) {
                    clear_command(&command);
                    free(buffer);
                    return command;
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
                    if(handle_env_variable(str, &buffer, &buf_size, &buf_index, &end_index, &quoted, &in_arg, true) == -1) {
                        clear_command(&command);
                        free(buffer);
                        return command;
                    }
                } else {
                    buffer[buf_index] = str[end_index];
                    buffer[++buf_index] = '\0';
                }
            }
        }

        ++end_index;
    }

    if(finalize_argument(&buffer, &command, &arg_count, &quoted, &in_arg, &buf_index, strlen(str)) == -1) {
        clear_command(&command);
        free(buffer);
        return command;
    }
    free(buffer);
    command.argc = arg_count;
    
    return command;
}

