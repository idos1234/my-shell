#include "../include/autocomplete_struct.h"

AutocompleteResult* init_autocomplete() {
    AutocompleteResult* auto_complete_result = calloc(1, sizeof(AutocompleteResult));
    if (auto_complete_result == nullptr) return nullptr;

    auto_complete_result->count = 0;
    auto_complete_result->input_word_length = 0;
    auto_complete_result->matches = nullptr;

    return auto_complete_result;
}

int count_escape_spaces(const char* str, int len) {
    int count = 0;
    for (int i = 0; i < len; ++i)
    {
        if(str[i] == '\\' && str[i+1] == ' ') {
            ++count;
        }
    }

    return count;
}

// Comparison function for qsort to sort autocomplete matches alphabetically
int cmp_str(const void* a, const void* b) {
    return strcmp(*(const char**)a, *(const char**)b);
}

// Check if a match already exists in the autocomplete result list to avoid duplicates
bool already_matched(AutocompleteResult* result, const char* match) {
    for (int i = 0; i < result->count; i++) {
        if (strcmp(result->matches[i], match) == 0) {
            return true;
        }
    }
    return false;
}

// Free all memory allocated for the autocomplete result structure
void freeAutocompleteResult(AutocompleteResult* result) {
    if (result == nullptr) {
        return;
    }
    
    if (result->matches != nullptr) {
        for (int i = 0; i < result->count; i++) {
            free(result->matches[i]);
        }
        free(result->matches);
    }
    
    free(result);
}