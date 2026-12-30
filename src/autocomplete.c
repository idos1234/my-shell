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

