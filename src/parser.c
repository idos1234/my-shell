#include "../include/parser.h"

// Helper function to finalize command parsing and check for validity
static bool finish_command(Command* cmd, bool is_background) {
    if (cmd->argc == 0 || cmd->argv == nullptr || cmd->argv[0] == nullptr || cmd->argv[0][0] == '\0') {
        fprintf(stderr, "myshell: syntax error: missing command\n");
        return false;
    }
    if (is_background) cmd->is_background = true;
    if (check_for_redirect(cmd) != 0) return false;
    return true;
}

Pipeline parse_pipeline(char *str, bool is_background) {
    // create pipeline obj
    Pipeline pipeline = {0};
    
    //initialize pipeline
    init_pipeline(&pipeline, is_background, str);

    int start_index = 0;
    int cmd_idx = 0;
    int i = 0;

    while (str[i] != '\0') {
        if (str[i] == '|' && quotes_type(str, i) == 0) {
            // get sub string until |
            int len = i - start_index;
            char *sub_cmd_str = (char*)malloc(len + 1);
            strncpy(sub_cmd_str, str + start_index, len);
            sub_cmd_str[len] = '\0';

            //remove extra spaces - around the pipe line
            remove_extra_spaces(sub_cmd_str);
            
            // parse the current command
            pipeline.commands[cmd_idx] = parse_command(sub_cmd_str);
            // check if the command is valid
            if (!finish_command(&pipeline.commands[cmd_idx], is_background)) {
                free(sub_cmd_str);
                clear_pipeline(&pipeline);
                return pipeline;
            }
            if(is_background) {
                pipeline.commands[cmd_idx].is_background = true;
            }

            int code_redirect = check_for_redirect(&pipeline.commands[cmd_idx]); // check for redirects
            if(code_redirect != 0) {
                clear_pipeline(&pipeline);
                return pipeline;
            }
            
            free(sub_cmd_str);
            cmd_idx++;
            start_index = i + 1;
        }
        i++;
    }

    // handle the last command
    int len = i - start_index;
    char *sub_cmd_str = (char*)malloc(len + 1);
    strncpy(sub_cmd_str, str + start_index, len);
    sub_cmd_str[len] = '\0';
    
    remove_extra_spaces(sub_cmd_str);
    pipeline.commands[cmd_idx] = parse_command(sub_cmd_str);
    if (!finish_command(&pipeline.commands[cmd_idx], is_background)) {
        free(sub_cmd_str);
        clear_pipeline(&pipeline);
        return pipeline;
    }

    check_for_redirect(&pipeline.commands[cmd_idx]);
    
    free(sub_cmd_str);
    

    return pipeline;
}

BackgroundJob parse_background_job(char *str) {
    // create background job obj
    BackgroundJob bg_job = {0};

    //initialize bg job
    init_background_job(&bg_job, str);

    int start_index = 0;
    int background_job_idx = 0;
    int i = 0;

    while (str[i] != '\0') {
        if (str[i] == '&' && quotes_type(str, i) == 0) {
            // get sub string until &
            int len = i - start_index;
            char *sub_cmd_str = (char*)malloc(len + 1);
            strncpy(sub_cmd_str, str + start_index, len);
            sub_cmd_str[len] = '\0';

            //remove extra spaces - around the background job
            remove_extra_spaces(sub_cmd_str);

            if (strlen(sub_cmd_str) == 0) {
                free(sub_cmd_str);
                start_index = i + 1;
                i++;
                continue;
            }

            // parse the current background job
            bg_job.pipelines[background_job_idx].is_background = true;
            bg_job.pipelines[background_job_idx] = parse_pipeline(sub_cmd_str, true);
            free(sub_cmd_str);

            // parse_pipeline leaves command_count == 0 after a syntax error
            if (bg_job.pipelines[background_job_idx].command_count == 0) {
                bg_job.has_syntax_error = true;
                return bg_job;
            }

            ++background_job_idx;
            start_index = i + 1;
        }
        ++i;
    }
    

    if(i > start_index) {
        // handle the last background job
        int len = i - start_index;
        char *sub_cmd_str = (char*)malloc(len + 1);
        strncpy(sub_cmd_str, str + start_index, len);
        sub_cmd_str[len] = '\0';

        remove_extra_spaces(sub_cmd_str);
        bg_job.pipelines[background_job_idx] = parse_pipeline(sub_cmd_str, false);
        free(sub_cmd_str);


        if (bg_job.pipelines[background_job_idx].command_count == 0) {
            bg_job.has_syntax_error = true;
        }
    }
    
    return bg_job;
}
