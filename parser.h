#ifndef PARSER_H

#define PARSER_H
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "executor.h"
#include "command_struct.h"
#include "autocomplete_struct.h"
    

#define MAX_INPUT_SIZE 1024

bool read_user_input();
int count_number_of_commands(char* str);

int quotes_type(char* str, int char_index);

#endif