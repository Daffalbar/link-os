#include <stddef.h>
#include <link/keyboard.h>
#include <link/shell.h>
#include <link/string.h>
#include <link/terminal.h>

namespace {

constexpr size_t LINE_MAX = 128;

size_t length(const char* s) {
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

bool equals(const char* a, const char* b) {
    size_t n = length(a);
    return n == length(b) && memcmp(a, b, n) == 0;
}

void read_line(char* buffer) {
    size_t n = 0;
    while (true) {
        char c = kbd_getchar();
        if (c == '\n') break;
        if (c == '\b') {
            if (n > 0) {
                n--;
                term_putc('\b');
            }
        } else if (c >= ' ' && n < LINE_MAX - 1) {
            buffer[n++] = c;
            term_putc(c);
        }
    }
    buffer[n] = '\0';
    term_putc('\n');
}

void execute(char* line) {
    // pisahkan nama perintah dan argumennya
    char* args = line;
    while (*args && *args != ' ') args++;
    if (*args) *args++ = '\0';

    if (line[0] == '\0') return;

    if (equals(line, "help")) {
        term_write("help   - daftar perintah\n"
                   "clear  - bersihkan layar\n"
                   "echo   - tampilkan teks\n");
    } else if (equals(line, "clear")) {
        term_clear();
    } else if (equals(line, "echo")) {
        term_write(args);
        term_putc('\n');
    } else {
        term_write("Perintah tidak dikenal: ");
        term_write(line);
        term_putc('\n');
    }
}

}  // namespace

void shell_run() {
    char line[LINE_MAX];
    while (true) {
        term_write("link@localhost:~$ ");
        read_line(line);
        execute(line);
    }
}
