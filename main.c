#include "parser.h"

void sigchld_handler(int sig) {
    // clear all terminated child processes to prevent zombie processes
    while (waitpid(-1, nullptr, WNOHANG) > 0) {
        // clear until there are no more terminated child processes
    }
}

int main() {
    char shell_prompt[100];
    scanf("%99[^\n]", shell_prompt); // Read the shell prompt from input
    for (size_t i = 0; i < strlen(shell_prompt); ++i) {
        char c = shell_prompt[i];
        printf("%d", quotes_type(shell_prompt, i));
    }

    return 0;


    const char* home = getenv("HOME");
    if(home == nullptr) {
        fprintf(stderr, "myshell: warning: HOME is not set, staying in the current directory\n");
    } else {
        chdir(home);
    }


    signal(SIGINT, SIG_IGN);   // prevent the shell from being interrupted by Ctrl+C
    signal(SIGTSTP, SIG_IGN);  // prevent the shell from being interrupted by Ctrl+Z
    signal(SIGTTIN, SIG_IGN);  // prevent the shell from being stopped by terminal input signals 
    signal(SIGTTOU, SIG_IGN);  // prevent the shell from being stopped by terminal output signals
    
    struct sigaction sa_chld;
    sa_chld.sa_handler = sigchld_handler;
    sigemptyset(&sa_chld.sa_mask);
    sa_chld.sa_flags = SA_RESTART; // to not interrupt system calls
    sigaction(SIGCHLD, &sa_chld, nullptr);

    while(read_user_input()) {}

    return 0;
}