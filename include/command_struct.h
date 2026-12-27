#ifndef COMMAND_STRUCT_H
#define COMMAND_STRUCT_H

#include <stdlib.h>

typedef struct {
    char **argv;
    int argc;
    int* arg_quoted;
    char* output_filename;
    char* input_filename;
    bool append_output;
    char* heredoc_delimiter;
    bool is_background;
} Command;

typedef struct {
    Command *commands;
    int command_count;
    bool is_background;
} Pipeline;

typedef struct {
    Pipeline* pipelines;
    int pipeline_count;
    bool has_syntax_error;
} BackgroundJob;

bool init_command(Command* command, const char* str);
bool init_pipeline(Pipeline* pipeline, bool is_background, const char* str);
bool init_background_job(BackgroundJob* bg_job, const char* str);

void clear_command(Command* command);
void clear_pipeline(Pipeline* pipeline);
void clear_background_job(BackgroundJob* bg_job);

#endif