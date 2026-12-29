#ifndef AUTOCOMPLETE_H

#define AUTOCOMPLETE_H
#include <stdio.h>
#include <dirent.h>
#include <unistd.h>

#include "autocomplete_struct.h"
#include "quote_utils.h"


extern char dest[256];

AutocompleteResult* handleTabAutocomplete(char* input, int cursor_index); // Handle tab autocomplete

#endif