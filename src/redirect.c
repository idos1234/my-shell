#include "redirect.h"

bool is_operator(char* str) {
    return (
        !strcmp(str, ">") ||
        !strcmp(str, ">>") ||
        !strcmp(str, "<") ||
        !strcmp(str, "<<") ||
        !strcmp(str, "&")
    );
}

int check_for_redirect(Command* command) {
    for (int i = 0; i < command->argc; ++i)
    {
        // check for output redirection
        if(!strcmp(command->argv[i], ">") && !command->arg_quoted[i]) {
            //check if file exists
            if(i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing file name after '>'\n");
                return -1;
            }
            //clear previous file
            if(command->output_filename) {
                free(command->output_filename);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            //set the new file
            command->output_filename = strdup(command->argv[i + 1]);
            if(!command->output_filename) {
                return -1;
            }

            //set append as false
            command->append_output = false;

            //remove > and filename from the argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            //remove > and filename from the argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }
            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }
            
            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if(!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if(i >= command->argc) {
                break;
            }
            --i;
        }

        // check for output redirection
        else if(!strcmp(command->argv[i], "<") && !command->arg_quoted[i]) {
            //check if file exists
            if(i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing file name after '<'\n");
                return -1;
            }
            //clear previous file
            if(command->input_filename) {
                free(command->input_filename);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            //set the new file
            command->input_filename = strdup(command->argv[i + 1]);
            if(!command->input_filename) {
                return -1;
            }

            //remove < and filename from the argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            //remove > and filename from the argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }

            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }

            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if(!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if(i >= command->argc) {
                break;
            }
            --i;
        }

        // check for output - append redirection
        else if(!strcmp(command->argv[i], ">>") && !command->arg_quoted[i]) {
            //check if file exists
            if(i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing file name after '>>'\n");
                return -1;
            }
            //clear previous file
            if(command->output_filename) {
                free(command->output_filename);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            //set the new file
            command->output_filename = strdup(command->argv[i + 1]);
            if(!command->output_filename) {
                return -1;
            }

            //set append as true
            command->append_output = true;

            //remove >> and filename from the argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            //remove > and filename from the argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }

            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }
            
            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if(!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if(i >= command->argc) {
                break;
            }
            --i;
        }

        // check for input - heredoc redirection
        else if(!strcmp(command->argv[i], "<<") && !command->arg_quoted[i]) {
            if (i == (command->argc - 1)) {
                fprintf(stderr, "myshell: syntax error: missing delimiter after '<<'\n");
                return -1;
            }

            // Clear previous delimiter if exists
            if (command->heredoc_delimiter) {
                free(command->heredoc_delimiter);
            }

            if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i+1]) {
                fprintf(stderr, "myshell: syntax error: missing unexpected token after '>'\n");
                return -1;
            }

            // Set the new delimiter and clean any hidden \r, \n, or spaces
            command->heredoc_delimiter = strdup(command->argv[i + 1]);
            if (!command->heredoc_delimiter) {
                return -1;
            }

            int delim_len = strlen(command->heredoc_delimiter);
            while (delim_len > 0 && (command->heredoc_delimiter[delim_len - 1] == '\n' || 
                                     command->heredoc_delimiter[delim_len - 1] == '\r' || 
                                     command->heredoc_delimiter[delim_len - 1] == ' ' || 
                                     command->heredoc_delimiter[delim_len - 1] == '\t')) {
                command->heredoc_delimiter[delim_len - 1] = '\0';
                delim_len--;
            }

            // Remove << and the delimiter from argv
            free(command->argv[i]);
            free(command->argv[i + 1]);

            // Remove << and the delimiter from argv
            for (int j = i; j <= command->argc - 2; ++j) {
                command->argv[j] = command->argv[j + 2];
            }

            //remove > and filename from the arg_quoted
            for (int j = i; j <= command->argc - 3; ++j) {
                command->arg_quoted[j] = command->arg_quoted[j + 2];
            }

            command->argc = command->argc - 2;
            command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
            if (!command->argv) {
                return -1;
            }
            command->argv[command->argc] = nullptr;

            if (i >= command->argc) {
                break;
            }
            --i;
        }
    }

    return 0;
}
