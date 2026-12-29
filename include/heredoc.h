#ifndef HEREDOC_H

#define HEREDOC_H

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

int read_heredoc(const char* delimiter);
void close_heredocs(int* fds, int n); // close all heredoc read-ends in the array (skips -1)

#endif