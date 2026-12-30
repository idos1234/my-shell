#include "../include/redirect.h"

bool is_operator(char* str) {
    return (
        !strcmp(str, ">") ||
        !strcmp(str, ">>") ||
        !strcmp(str, "<") ||
        !strcmp(str, "<<") ||
        !strcmp(str, "&")
    );
}

// 0 - quoted or not redirect, 1 - >, 2 - <, 3 - >>, 4 - <<
int redirect_kind(Command* command, int i) {
    if(command->arg_quoted[i]) {
        return 0;
    }

    if(!strcmp(command->argv[i], ">")) return 1;
    if(!strcmp(command->argv[i], "<")) return 2;
    if(!strcmp(command->argv[i], ">>")) return 3;
    if(!strcmp(command->argv[i], "<<")) return 4;

    return 0;
}

const char* redirect_to_string(int op) {
    switch (op)
    {
    case 1:
        return ">";
        break;
    case 2:
        return "<";
        break;
    case 3:
        return ">>";
        break;
    case 4:
        return "<<";
        break;
    }
}

char* get_redirect_target(Command* command, int i, int op) {
    if(i == (command->argc - 1)) {
        fprintf(stderr, "myshell: syntax error: missing file name after '%s'\n", redirect_to_string(op));
        return nullptr;
    }
    if(is_operator(command->argv[i + 1]) && !command->arg_quoted[i + 1]) {
        fprintf(stderr, "myshell: syntax error: missing unexpected token after '%s'\n", redirect_to_string(op));
        return nullptr;
    }

    return strdup(command->argv[i + 1]);
}

// sets the field by the value
// field is 'command->output_filename' for example
void set_field(char** field, char* value) {
    //clear previous field
    if(*field) {
        free(*field);
    }

    //set the new field
    *field = value;
}

int remove_tokens(Command* command, int i, int n) {
    // free the tokens in argv
    for (int j = 0; j < n; ++j)
    {
        free(command->argv[i + j]);
    }

    //remove tokens from the argv
    for (int j = i; j <= command->argc - n; ++j) {
        command->argv[j] = command->argv[j + n];
    }

    //remove tokens from the arg_quoted
    for (int j = i; j <= command->argc - n - 1; ++j) {
        command->arg_quoted[j] = command->arg_quoted[j + n];
    }

    command->argc = command->argc - n;
    command->argv = realloc(command->argv, (command->argc + 1) * sizeof(char*));
    if(!command->argv) {
        return -1;
    }
    command->argv[command->argc] = nullptr;

    return 0;
}

int check_for_redirect(Command* command) {

    for (int i = 0; i < command->argc; ++i) {
        int op = redirect_kind(command, i);
        if(op == 0) continue;

        char* target = get_redirect_target(command, i, op);
        if(target == nullptr) { 
            return -1;
        }

        char** pfield;
        switch (op)
        {
        case 1:
            pfield = &command->output_filename;
            command->append_output = false;
            break;
        case 2:
            pfield = &command->input_filename;
            break;
        case 3:
            pfield = &command->output_filename;
            command->append_output = true;
            break;
        case 4:
            pfield = &command->heredoc_delimiter;
            break;
        default:
            break;
        }

        set_field(pfield, target);

        if(remove_tokens(command, i, 2) == -1) {
            return -1;
        }


        if(i >= command->argc) {
            break;
        }
        --i;
    }

    return 0;
}
