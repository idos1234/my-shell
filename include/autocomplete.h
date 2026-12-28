#ifndef AUTOCOMPLETE_H

#define AUTOCOMPLETE_H
#include <stddef.h>
#include <stdio.h>

#include "autocomplete_struct.h"
#include "quote_utils.h"
#include <dirent.h>
#include <unistd.h>

extern char dest[256];

void shift_right(char *str, size_t index);
void shift_left(char *str, size_t index);
void remove_escape_space(char* str);
char* add_escape_space(const char* src, int quote_type);
AutocompleteResult* handleTabAutocomplete(char* input, int cursor_index); // Handle tab autocomplete

#endif