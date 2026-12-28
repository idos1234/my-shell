#ifndef BUILTINS_H

#define BUILTINS_H

#define NUMBER_OF_BUILTIN 2

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

extern const char* builting_commands[NUMBER_OF_BUILTIN];

bool is_buitlin(char* command);
int execute_cd(char ** argv);
int execute_quit();
int execute_builtin(char **argv);

#endif