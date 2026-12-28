#ifndef REDIRECT_H

#define REDIRECT_H
#include <stdio.h>
#include <string.h>

#include "command_struct.h"

bool is_operator(char* str);
int check_for_redirect(Command* command);

#endif