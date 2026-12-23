#include <stdint.h>
#include <link/string.h>
#include <link/terminal.h>
#include "font8x8_basic.h"

namespace {

constexpr uint32_t BG = 0x00102040;
constexpr uint32_t FG = 0x00E0E0E0;
constexpr uint64_t CHAR_W = 8;
constexpr uint64_t CHAR_H = 16;  // font 8x8, tiap baris digambar dua kali
constexpr uint64_t MAX_COLS = 240;
constexpr uint64_t MAX_ROWS = 80;

limine_framebuffer* screen = nullptr;
char cells[MAX_ROWS][MAX_COLS];  // isi layar, dipakai saat scroll
uint64_t cols = 0, rows = 0;
uint64_t cur_x = 0, cur_y = 0;

void draw_cell(uint64_t cx, uint64_t cy, char c, bool cursor = false) {
    auto* pixels = static_cast<volatile uint32_t*>(screen->address);
    const uint64_t stride = screen->pitch / 4;
    const unsigned char* glyph = font8x8_basic[static_cast<unsigned char>(c) & 0x7F];

    for (uint64_t y = 0; y < CHAR_H; y++) {
        for (uint64_t x = 0; x < CHAR_W; x++) {
            bool on = (glyph[y / 2] >> x) & 1;
            if (cursor && y >= CHAR_H - 2) on = true;
            pixels[(cy * CHAR_H + y) * stride + cx * CHAR_W + x] = on ? FG : BG;
        }
    }
}

void scroll() {
    for (uint64_t y = 1; y < rows; y++) {
        for (uint64_t x = 0; x < cols; x++) {
            if (cells[y - 1][x] != cells[y][x]) draw_cell(x, y - 1, cells[y][x]);
        }
        memcpy(cells[y - 1], cells[y], cols);
    }
    for (uint64_t x = 0; x < cols; x++) {
        cells[rows - 1][x] = ' ';
        draw_cell(x, rows - 1, ' ');
    }
}

void newline() {
    cur_x = 0;
    if (++cur_y >= rows) {
        cur_y = rows - 1;
        scroll();
    }
}

}  // namespace

void term_clear() {
    if (screen == nullptr) return;
    auto* pixels = static_cast<volatile uint32_t*>(screen->address);
    for (uint64_t i = 0; i < screen->height * (screen->pitch / 4); i++) pixels[i] = BG;
    memset(cells, ' ', sizeof(cells));
    cur_x = cur_y = 0;
    draw_cell(0, 0, ' ', true);
}

void term_init(limine_framebuffer* fb) {
    screen = fb;
    cols = fb->width / CHAR_W;
    rows = fb->height / CHAR_H;
    if (cols > MAX_COLS) cols = MAX_COLS;
    if (rows > MAX_ROWS) rows = MAX_ROWS;
    term_clear();
}

void term_putc(char c) {
    if (screen == nullptr) return;
    draw_cell(cur_x, cur_y, cells[cur_y][cur_x]);  // hapus cursor lama

    if (c == '\n') {
        newline();
    } else if (c == '\b') {
        if (cur_x > 0) {
            cur_x--;
        } else if (cur_y > 0) {
            cur_y--;
            cur_x = cols - 1;
        }
        cells[cur_y][cur_x] = ' ';
        draw_cell(cur_x, cur_y, ' ');
    } else {
        cells[cur_y][cur_x] = c;
        draw_cell(cur_x, cur_y, c);
        if (++cur_x >= cols) newline();
    }

    draw_cell(cur_x, cur_y, cells[cur_y][cur_x], true);
}

void term_write(const char* s) {
    while (*s) term_putc(*s++);
}
