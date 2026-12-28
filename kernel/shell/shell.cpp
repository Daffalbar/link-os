#include <stddef.h>
#include <link/demo.h>
#include <link/keyboard.h>
#include <link/memory.h>
#include <link/process.h>
#include <link/ramfs.h>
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

void print_number(size_t value) {
    char digits[24];
    int i = 23;
    digits[i] = '\0';
    do {
        digits[--i] = '0' + value % 10;
        value /= 10;
    } while (value);
    term_write(&digits[i]);
}

// angka tanpa tanda; -1 jika bukan angka
int parse_number(const char* s) {
    if (*s == '\0') return -1;
    int value = 0;
    for (; *s; s++) {
        if (*s < '0' || *s > '9' || value > 100000) return -1;
        value = value * 10 + (*s - '0');
    }
    return value;
}

// memisahkan kata pertama, mengembalikan sisanya
char* split(char* text) {
    while (*text && *text != ' ') text++;
    if (*text) *text++ = '\0';
    return text;
}

void show_process(int pid, const char* name, const char* state) {
    print_number(pid);
    term_write("  ");
    term_write(state);
    term_write("  ");
    term_write(name);
    term_putc('\n');
}

void show_file(const char* name, size_t size) {
    term_write(name);
    term_write("  ");
    print_number(size);
    term_write(" byte\n");
}

void show_memory() {
    size_t used = pmm_used_pages();
    size_t total = pmm_total_pages();
    term_write("Page terpakai : ");
    print_number(used);
    term_write(" (");
    print_number(used * 4);
    term_write(" KiB)\nPage total    : ");
    print_number(total);
    term_write(" (");
    print_number(total * 4 / 1024);
    term_write(" MiB)\n");
}

void show_content(const char* name) {
    char content[512];
    int n = fs_read(name, content, sizeof(content));
    if (n < 0) {
        term_write("File tidak ditemukan\n");
        return;
    }
    for (int i = 0; i < n; i++) term_putc(content[i]);
    term_putc('\n');
}

void execute(char* line) {
    // pisahkan nama perintah dan argumennya
    char* args = split(line);

    if (line[0] == '\0') return;

    if (equals(line, "help")) {
        term_write("help   - daftar perintah\n"
                   "clear  - bersihkan layar\n"
                   "echo   - tampilkan teks\n"
                   "mem    - pemakaian memori\n"
                   "ps     - daftar proses\n"
                   "kill   - hentikan proses: kill <pid>\n"
                   "threads  - demo 3 thread\n"
                   "prodcons - demo producer-consumer\n"
                   "ls     - daftar file\n"
                   "touch  - buat file: touch <nama>\n"
                   "write  - isi file: write <nama> <teks>\n"
                   "cat    - baca file: cat <nama>\n"
                   "rm     - hapus file: rm <nama>\n");
    } else if (equals(line, "clear")) {
        term_clear();
    } else if (equals(line, "echo")) {
        term_write(args);
        term_putc('\n');
    } else if (equals(line, "mem")) {
        show_memory();
    } else if (equals(line, "ps")) {
        term_write("PID  STATUS  NAMA\n");
        proc_list(show_process);
    } else if (equals(line, "kill")) {
        int pid = parse_number(args);
        if (pid < 0 || proc_kill(pid) != 0) term_write("Gagal: cek PID di ps\n");
    } else if (equals(line, "threads")) {
        demo_threads_start();
    } else if (equals(line, "prodcons")) {
        demo_producer_consumer_start();
    } else if (equals(line, "ls")) {
        fs_list(show_file);
    } else if (equals(line, "touch")) {
        if (fs_create(args) != 0) term_write("Gagal membuat file\n");
    } else if (equals(line, "write")) {
        char* text = split(args);
        if (fs_write(args, text, length(text)) < 0) term_write("Gagal: buat dulu dengan touch\n");
    } else if (equals(line, "cat")) {
        show_content(args);
    } else if (equals(line, "rm")) {
        if (fs_remove(args) != 0) term_write("File tidak ditemukan\n");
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
