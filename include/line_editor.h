#ifndef LINE_EDITOR_H

#define LINE_EDITOR_H

#define MAX_INPUT_SIZE 1024

#include "parser.h"

extern char history[100][MAX_INPUT_SIZE];
extern int history_count;

// Wait for commands
// true - for normal commands
// false - for interruption - stop shell
bool read_user_input();

#endif