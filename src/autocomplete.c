#include "../include/autocomplete.h"

char dest[256];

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

bool is_first_word_in_command_line(char* input, int cursor_index, int* i) {
    for (*i = cursor_index - 1; *i >= 0; --(*i))
    {
        if(input[*i] == ' ' && !quotes_type(input, *i) && (*i == 0 || input[(*i)-1] != '\\')) {
            return false;
        }
    }

    return true;
}

int extract_word_and_directory(char* input, int cursor_index, int i, int* quote_type, char** word, char** dir, int* slash_index) {
    // copy the last word into a variable
    int length = cursor_index - i;
    if(i == -1) {
        --length;
    } else if(input[i + 1] == '"' || input[i + 1] == '\'') {
        ++i;
        *quote_type = quotes_type(input, i);
    }

    char* command = (char*)calloc(length + 1, sizeof(char));
    if(!command) {
        return -1;
    }
    memcpy(command, input + i + 1, length);

    // search for slash
    for (*slash_index = length - 1; *slash_index >= 0; --(*slash_index))
    {
        if(command[*slash_index] == '/') {
            break;
        }
    }

    if(*slash_index == -1) {
        // current directory - dest

        // copy the last word into a variable
        *word = (char*)calloc(length + 1, sizeof(char));
        if(!(*word)) {
            free(command);
            return -1;
        }
        memcpy(*word, command, length);

        // copy the dest to dir
        *dir = (char*)calloc(strlen(dest) + 1, sizeof(char));
        if(!(*dir)) {
            free(*word);
            free(command);
            return -1;
        }
        memcpy(*dir, dest, strlen(dest));
    } else {
        // copy the last word into a variable
        *word = (char*)calloc(length - *slash_index + 1, sizeof(char));
        if(!(*word)) {
            free(command);
            return -1;
        }
        memcpy(*word, command + *slash_index + 1, length - *slash_index);

        // copy the directory
        size_t dir_len = (*slash_index == 0) ? 1 : (size_t)(*slash_index);
        *dir = (char*)calloc(dir_len + 1, sizeof(char));
        if(!(*dir)) {
            free(*word);
            free(command);
            return -1;
        }
        memcpy(*dir, command, dir_len);

        remove_escape_space(*dir);
        remove_escape_space(*word);
    }
    free(command);

    return 0;
}

int find_directory_autocomplete_matches(AutocompleteResult* auto_complete_result, const char* dir, const char* word, int quote_type, bool check_executability) {
    // open the directory and read from it
    DIR* pdir = opendir(dir);

    if(pdir == nullptr) {
        return -2;
    }

    struct dirent *entry;
    // search for auto complete options in the directory
    while ((entry = readdir(pdir)) != NULL) {
        if(!strncmp(entry->d_name, word, strlen(word))) {
            if(check_executability) {
                char* full_path = malloc(strlen(entry->d_name) + strlen(dir) + 2);
                if(!full_path) {
                    closedir(pdir);
                    return -1;
                }

                snprintf(full_path, strlen(dir) + strlen(entry->d_name) + 2, "%s/%s", dir, entry->d_name);

                if(access(full_path, X_OK)) {
                    free(full_path);
                    continue; // skip this path if not executable
                }

                free(full_path);
            }


            if (already_matched(auto_complete_result, entry->d_name)) {
                continue;
            }

            char* final_name = add_escape_space(entry->d_name, quote_type);
            if(final_name == nullptr) {
                closedir(pdir);
                return -1;
            }                

            //add the current suffix to the matched autocomplete results
            char** temp = realloc(auto_complete_result->matches, (auto_complete_result->count + 1) * sizeof(char*));
            if (temp == nullptr) {
                free(final_name);
                closedir(pdir);
                return -1;
            } else {
                auto_complete_result->matches = temp;
                auto_complete_result->matches[auto_complete_result->count] = final_name;
                ++auto_complete_result->count;
            }
        }

    }
    
    closedir(pdir);

    return 0;
}

char* get_path() {
    const char* path_env = getenv("PATH");
    char* path = path_env ? strdup(path_env) : nullptr;;
    return path;
}

char** split_path_to_directories(int* num_of_dirs, const char* path) {
    *num_of_dirs = 1;
    //get all directories in the PATH variable
    for (size_t i = 0; i < strlen(path); ++i)
    {
        if(path[i] == ':') {
            ++(*num_of_dirs);
        }
    }

    char** dirs = calloc(*num_of_dirs, sizeof(char*));
    if(!dirs) {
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
                for (int j = 0; j < dir_index; ++j)
                {
                    free(dirs[j]);
                }
                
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
        for (int j = 0; j < dir_index; ++j)
        {
            free(dirs[j]);
        }
        return nullptr;
    }

    memcpy(dirs[dir_index], path + start_index, length);

    dirs[dir_index][length] = '\0';

    return dirs;

}

int find_path_autocomplete_matches(AutocompleteResult* auto_complete_result, const char* word, int quote_type) {
    char* path = get_path();
    if(!path) {
        return -1;
    }
    
    int num_of_dirs;
    char** dirs = split_path_to_directories(&num_of_dirs, path);
    if(!dirs) {
        free(path);
        return -1;
    }


    for (int i = 0; i < num_of_dirs; ++i)
    {
        int code = find_directory_autocomplete_matches(auto_complete_result, dirs[i], word, quote_type, true);

        if(code == -1) {
            for (int j = 0; j < num_of_dirs; ++j)
            {
                if (dirs[j] != NULL) {
                    free(dirs[j]);
                    dirs[j] = NULL;
                }
            }
            free(dirs);
            free(path);
            return -1;
        }else if(code == -2) {
            free(dirs[i]);
            dirs[i] = NULL;
            continue;
        }

        free(dirs[i]);
    }

    free(dirs);
    free(path);

    return 0;
}

// Handle tab autocomplete
AutocompleteResult* handleTabAutocomplete(char* input, int cursor_index) {
    AutocompleteResult* auto_complete_result = init_autocomplete();
    if(!auto_complete_result) {
        return nullptr;
    }

    // check if this is the first word
    int quote_type = 0;
    int i;
    bool is_first_command = is_first_word_in_command_line(input, cursor_index, &i);

    char* word;
    char* dir;
    int slash_index = -1;
    if(extract_word_and_directory(input, cursor_index, i, &quote_type, &word, &dir, &slash_index) == -1) {
        freeAutocompleteResult(auto_complete_result);
        return nullptr;
    }
    remove_escape_space(word);

    auto_complete_result->input_word_length = strlen(word);

    if(!is_first_command || slash_index != -1) {
        if(find_directory_autocomplete_matches(auto_complete_result, dir, word, quote_type, false) != 0) {
            free(dir);
            free(word);
            freeAutocompleteResult(auto_complete_result);
            return nullptr;
        }
    } else {
        int code = find_path_autocomplete_matches(auto_complete_result, word, quote_type);

        if(code == -1) {
            free(dir);
            free(word);
            freeAutocompleteResult(auto_complete_result);
            return nullptr;
        }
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

