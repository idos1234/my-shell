#ifndef PARSER_H

#define PARSER_H
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "executor.h"
#include "quote_utils.h"
#include "redirect.h"
#include "tokenizer.h"
#include "terminal.h"
#include "line_editor.h"
#include "command_struct.h"
#include "autocomplete_struct.h"
    

bool read_user_input();
BackgroundJob parse_background_job(char *str);


#endif