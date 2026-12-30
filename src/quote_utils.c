#include "../include/quote_utils.h"

// Function to determine the type of quotes surrounding a character in a string
// 0 - No quotes, 1 - Single quotes, 2 - Double quotes, 3 - escaped character
int quotes_type(const char* str, int char_index) {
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

bool has_unclosed_quote(const char* str) {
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

