#ifndef TOKENIZER_H

#define TOKENIZER_H
#include <string.h>

#include "quote_utils.h"
#include "command_struct.h"

bool end_buffer(char* buf, Command* command, int arg_count, bool quoted);
Command parse_command(char* str);

#endif