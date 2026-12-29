#ifndef EXECUTOR_H

#define EXECUTOR_H

#include <fcntl.h>
#include <sys/wait.h>

#include "command_struct.h"
#include "autocomplete.h"
#include "builtins.h"
#include "heredoc.h"

extern char dest[256];

int execute_background_job(BackgroundJob *bg_job);

#endif