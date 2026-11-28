#include <cstdio>
#include <curses.h>
#include <unistd.h>
#include <termios.h>

int main() {
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        std::fputs("Run the terminal probe in a terminal or PTY.\n", stderr);
        return 1;
    }
    struct termios original;
    if (tcgetattr(STDIN_FILENO, &original) == -1) {
        std::perror("tcgetattr");
        return 1;
    }
    SCREEN *screen = newterm(nullptr, stdout, stdin);
    if (!screen) {
        tcsetattr(STDIN_FILENO, TCSANOW, &original);
        std::fputs("newterm failed; check TERM and terminfo.\n", stderr);
        return 1;
    }
    bool rendered = addstr("IRIS terminal probe") != ERR && refresh() != ERR;
    bool restored = endwin() != ERR;
    delscreen(screen);
    if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1) {
        std::perror("tcsetattr");
        return 1;
    }
    if (rendered && restored) {
        std::puts("ncurses: render/restore OK");
        return 0;
    }
    std::fputs("ncurses render/restore failed\n", stderr);
    return 1;
}
