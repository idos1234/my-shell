#ifndef QUOTE_UTILS_H

#define QUOTE_UTILS_H

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

int quotes_type(const char* str, int char_index);
bool has_unclosed_quote(const char* str);
void remove_extra_spaces(char *str);
int count_number_of_commands(const char* str);
int count_number_of_pipelines(const char* str);
int count_number_of_background_jobs(const char* str);

#endif