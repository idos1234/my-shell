#ifndef TERMINAL_H

#define TERMINAL_H
#include <unistd.h>
#include <termios.h>
#include <stdlib.h>
#include <stdio.h>


extern struct termios orig_termios;

// Restores the terminal to its default "cooked" state
void disableRawMode();
// Configures the terminal into raw mode
void enableRawMode();

#endif
