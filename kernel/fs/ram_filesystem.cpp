#include <link/memory.h>
#include <link/ramfs.h>
#include <link/string.h>

namespace {

constexpr size_t MAX_FILES = 32;
constexpr size_t NAME_MAX = 32;  // termasuk '\0'

struct File {
    bool used;
    char name[NAME_MAX];
    void* data;   // dari kmalloc, nullptr jika kosong
    size_t size;
};

File files[MAX_FILES];

// panjang nama, 0 jika tidak sah
size_t name_length(const char* name) {
    if (name == nullptr) return 0;
    size_t n = 0;
    while (n < NAME_MAX && name[n]) n++;
    return n < NAME_MAX ? n : 0;
}

File* find(const char* name) {
    size_t n = name_length(name);
    if (n == 0) return nullptr;
    for (File& f : files) {
        // n + 1 supaya '\0' ikut dibandingkan
        if (f.used && memcmp(f.name, name, n + 1) == 0) return &f;
    }
    return nullptr;
}

}  // namespace

int fs_create(const char* name) {
    size_t n = name_length(name);
    if (n == 0 || find(name) != nullptr) return -1;
    for (File& f : files) {
        if (f.used) continue;
        memcpy(f.name, name, n + 1);
        f.data = nullptr;
        f.size = 0;
        f.used = true;
        return 0;
    }
    return -1;  // penuh
}

int fs_write(const char* name, const void* data, size_t len) {
    File* f = find(name);
    if (f == nullptr || (data == nullptr && len > 0)) return -1;

    void* copy = nullptr;
    if (len > 0) {
        copy = kmalloc(len);
        if (copy == nullptr) return -1;  // isi lama tetap aman
        memcpy(copy, data, len);
    }
    kfree(f->data);
    f->data = copy;
    f->size = len;
    return static_cast<int>(len);
}

int fs_read(const char* name, void* buf, size_t max) {
    File* f = find(name);
    if (f == nullptr || (buf == nullptr && max > 0)) return -1;
    size_t n = f->size < max ? f->size : max;
    if (n > 0) memcpy(buf, f->data, n);
    return static_cast<int>(n);
}

int fs_remove(const char* name) {
    File* f = find(name);
    if (f == nullptr) return -1;
    kfree(f->data);
    f->used = false;
    return 0;
}

void fs_list(void (*visit)(const char* name, size_t size)) {
    for (const File& f : files) {
        if (f.used) visit(f.name, f.size);
    }
}
