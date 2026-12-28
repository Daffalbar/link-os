#include <link/memory.h>

namespace {

constexpr size_t HEAP_PAGES = 256;  // 1 MiB

// Label di depan setiap potongan. Ukurannya dijaga kelipatan 16.
struct alignas(16) Block {
    size_t size;   // isi potongan, tanpa label
    bool free;
    Block* next;
};

Block* head = nullptr;

void heap_init() {
    void* area = pmm_alloc_pages(HEAP_PAGES);
    if (area == nullptr) return;
    head = static_cast<Block*>(area);
    head->size = HEAP_PAGES * 4096 - sizeof(Block);
    head->free = true;
    head->next = nullptr;
}

}  // namespace

void* kmalloc(size_t size) {
    if (size == 0 || size > HEAP_PAGES * 4096) return nullptr;
    if (head == nullptr) heap_init();
    size = (size + 15) & ~static_cast<size_t>(15);  // bulatkan ke 16

    for (Block* b = head; b != nullptr; b = b->next) {
        if (!b->free || b->size < size) continue;

        // sisanya masih cukup besar? belah jadi dua
        if (b->size >= size + sizeof(Block) + 16) {
            auto* rest = reinterpret_cast<Block*>(
                reinterpret_cast<uint8_t*>(b + 1) + size);
            rest->size = b->size - size - sizeof(Block);
            rest->free = true;
            rest->next = b->next;
            b->size = size;
            b->next = rest;
        }
        b->free = false;
        return b + 1;  // alamat tepat setelah label
    }
    return nullptr;
}

void kfree(void* ptr) {
    if (ptr == nullptr) return;

    // hanya terima alamat yang memang pernah dibagikan
    for (Block* b = head; b != nullptr; b = b->next) {
        if (b + 1 != ptr || b->free) continue;
        b->free = true;

        // gabungkan potongan kosong yang bersebelahan
        for (Block* c = head; c != nullptr; c = c->next) {
            while (c->free && c->next != nullptr && c->next->free) {
                c->size += sizeof(Block) + c->next->size;
                c->next = c->next->next;
            }
        }
        return;
    }
}
