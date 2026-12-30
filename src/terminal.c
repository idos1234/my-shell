#include "../include/terminal.h"

struct termios orig_termios;

// Restores the terminal to its default "cooked" state
void disableRawMode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

// Configures the terminal into raw mode
void enableRawMode() {
    // Get current terminal attributes
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        perror("tcgetattr");
        exit(1);
    }

    // Register clean-up function to restore settings on exit
    static bool atexit_registered = false;
    if (!atexit_registered) {
        atexit(disableRawMode);
        atexit_registered = true;
    }

    struct termios raw = orig_termios;

    /*
     * Input Flags (c_iflag):
     * BRKINT: Turn off break condition triggering SIGINT
     * ICRNL: Stop translating Carriage Return (\r) to Newline (\n)
     * INPCK: Disable parity checking
     * ISTRIP: Disable stripping the 8th bit of characters
     * IXON: Disable software flow control (Ctrl-S / Ctrl-Q)
     */
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);


    /*
     * Control Flags (c_cflag):
     * CS8: Set character size to 8 bits per byte
     */
    raw.c_cflag |= (CS8);

    /*
     * Local Flags (c_lflag):
     * ECHO: Turn off echoing of typed characters
     * ICANON: Turn off canonical (line-by-line) mode
     * IEXTEN: Disable extended input processing (Ctrl-V)
     * ISIG: Disable signal characters (Ctrl-C to SIGINT, Ctrl-Z to SIGTSTP)
     */
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);

    /*
     * Control Characters (c_cc):
     * VMIN: Minimum number of bytes needed before read() can return
     * VTIME: Maximum time to wait before read() returns (in tenths of a second)
     */
    raw.c_cc[VMIN] = 1;  // Read returns as soon as 1 byte is available
    raw.c_cc[VTIME] = 0; // No timeout

    // Apply the changes immediately using TCSAFLUSH
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
        perror("tcsetattr");
        exit(1);
    }
}
