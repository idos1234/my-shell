#include "../include/heredoc.h"

void sigint_heredoc_handler(int sig) {
    // nothing to do here, just return to interrupt the read operation
}

int read_heredoc(const char* delimiter) {
    int fds[2];
    if (pipe(fds) == -1) {
        perror("myshell: pipe error");
        return -1;
    }

    // let Ctrl+C interrupt fgets
    struct sigaction sa;
    sa.sa_handler = sigint_heredoc_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    bool ok = true;
    char buffer[1024];
    while (true) {
        printf("> ");
        fflush(stdout);

        if (fgets(buffer, sizeof(buffer), stdin) == nullptr) {
            clearerr(stdin); // clear the error state of stdin
            printf("\n");
            ok = false;
            break;
        }

        // remove trailing newline, carriage return, spaces and tabs
        int len = strlen(buffer);
        while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r' ||
                           buffer[len - 1] == ' '  || buffer[len - 1] == '\t')) {
            buffer[--len] = '\0';
        }

        if (strcmp(buffer, delimiter) == 0) {
            break;
        }

        write(fds[1], buffer, strlen(buffer));
        write(fds[1], "\n", 1);
    }

    // always restore SIGINT to "ignored" - on every path
    signal(SIGINT, SIG_IGN);

    close(fds[1]);      // the writer is done - the reader will see EOF
    if (!ok) {
        close(fds[0]);
        return -1;
    }
    return fds[0];
}

// close all heredoc read-ends in the array (skips -1)
void close_heredocs(int* fds, int n) {
    for (int i = 0; i < n; ++i) {
        if (fds[i] != -1) close(fds[i]);
    }
}
