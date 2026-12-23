#include <stdint.h>
#include <link/string.h>

// Compiler bisa memanggil fungsi-fungsi ini sendiri, jadi kernel wajib punya.
// volatile mencegah GCC mengubah loop menjadi panggilan ke dirinya sendiri.
extern "C" void* memcpy(void* dest, const void* src, size_t n) {
    auto* d = static_cast<volatile uint8_t*>(dest);
    auto* s = static_cast<const uint8_t*>(src);
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dest;
}

extern "C" void* memmove(void* dest, const void* src, size_t n) {
    auto* d = static_cast<volatile uint8_t*>(dest);
    auto* s = static_cast<const uint8_t*>(src);
    if (reinterpret_cast<uintptr_t>(dest) < reinterpret_cast<uintptr_t>(src)) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else {
        for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dest;
}

extern "C" void* memset(void* dest, int value, size_t n) {
    auto* d = static_cast<volatile uint8_t*>(dest);
    for (size_t i = 0; i < n; i++) d[i] = static_cast<uint8_t>(value);
    return dest;
}

extern "C" int memcmp(const void* a, const void* b, size_t n) {
    auto* x = static_cast<const uint8_t*>(a);
    auto* y = static_cast<const uint8_t*>(b);
    for (size_t i = 0; i < n; i++) {
        if (x[i] != y[i]) return x[i] - y[i];
    }
    return 0;
}
