#ifndef AUTOCOMPLETE_STRUCT_H
#define AUTOCOMPLETE_STRUCT_H

#include <string.h>
#include <stdlib.h>

// Data structure for autocomplete results
typedef struct {
    char** matches;          // Dynamic array of matched strings
    int count;               // Total number of matches found
    int input_word_length;   // Length of the user's typed word prefix
} AutocompleteResult;

// Function declarations
int count_escape_spaces(const char* str, int len);
int cmp_str(const void* a, const void* b);
bool already_matched(AutocompleteResult* result, const char* match);
void freeAutocompleteResult(AutocompleteResult* result);
AutocompleteResult* handleTabAutocomplete(char* input, int cursor_index);

#endif // AUTOCOMPLETE_STRUCT_H