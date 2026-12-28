#ifndef PARSER_H

#define PARSER_H
#include <sys/ioctl.h>

#include "executor.h"
#include "redirect.h"
#include "tokenizer.h"
#include "terminal.h"
#include "line_editor.h"
    
// Helper function to finalize command parsing and check for validity
BackgroundJob parse_background_job(char *str);


#endif