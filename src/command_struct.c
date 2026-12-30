#include "../include/command_struct.h"

int count_number_of_commands(const char* str);
int count_number_of_pipelines(const char* str);
int count_number_of_background_jobs(const char* str);


bool init_command(Command* command, const char* str) {
    command->argv = nullptr;
    command->argc = 0;
    command->arg_quoted = nullptr;
    command->output_filename = nullptr;
    command->input_filename = nullptr;
    command->append_output = false;
    command->heredoc_delimiter = nullptr;
    command->is_background = false;

    if(str) {
        command->argc = count_number_of_commands(str);
        command->argv = (char**)calloc(command->argc + 1, sizeof(char*));
        if(!command->argv) {
            clear_command(command);
            return false;
        }
        command->argv[command->argc] = nullptr;

        // allocate memory for arg_quoted
        command->arg_quoted = (int*)calloc(command->argc + 1, sizeof(int));
        if(!command->arg_quoted) {
            clear_command(command);
            return false;
        }
    }
    return true;
}

bool init_pipeline(Pipeline* pipeline, bool is_background, const char* str) {
    pipeline->commands = nullptr;
    pipeline->command_count = 0;

    if(is_background) {
        pipeline->is_background = true;
    }

    pipeline->command_count = count_number_of_pipelines(str) + 1;

    pipeline->commands = (Command*)calloc(pipeline->command_count + 1, sizeof(Command));
    if(!pipeline->commands) {
        return false;
    }

    return true;
}

bool init_background_job(BackgroundJob* bg_job, const char* str) {
    bg_job->has_syntax_error = false;
    bg_job->pipeline_count = 0;
    bg_job->pipelines = nullptr;

    // calculate how many background jobs there are
    bg_job->pipeline_count = count_number_of_background_jobs(str) + 1;

    // get all the background job arrays
    bg_job->pipelines = (Pipeline*)calloc(bg_job->pipeline_count + 1, sizeof(Pipeline));
    if(!bg_job->pipelines) {
        return false;
    }

    return true;
}

void clear_command(Command* command) {
    for (int i = 0; i < command->argc; ++i)
    {
        free(command->argv[i]);
    }

    if(command->argv) {
        free(command->argv);
    }
    if(command->output_filename) {
        free(command->output_filename);
    }
    if(command->input_filename) {
        free(command->input_filename);
    }
    if(command->heredoc_delimiter) {
        free(command->heredoc_delimiter);
    }
    if(command->arg_quoted) {
        free(command->arg_quoted);
    }

    command->input_filename = nullptr;
    command->output_filename = nullptr;
    command->argv = nullptr;
    command->argc = 0;
    command->append_output = false;
    command->is_background = false;
    command->heredoc_delimiter = nullptr;
    command->arg_quoted = nullptr;
    
}

void clear_pipeline(Pipeline* pipeline) {
    for (int i = 0; i < pipeline->command_count; ++i)
    {
        clear_command(&pipeline->commands[i]);
    }

    if(pipeline->commands) {
        free(pipeline->commands);
    }

    pipeline->commands = nullptr;
    pipeline->command_count = 0;
}

void clear_background_job(BackgroundJob* bg_job) {
    for (int i = 0; i < bg_job->pipeline_count; ++i)
    {
        clear_pipeline(&bg_job->pipelines[i]);
    }

    if(bg_job->pipelines) {
        free(bg_job->pipelines);
    }

    bg_job->pipelines = nullptr;
    bg_job->pipeline_count = 0;
}