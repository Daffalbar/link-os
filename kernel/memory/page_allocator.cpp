#include <link/limine.h>
#include <link/memory.h>
#include <link/string.h>

extern volatile struct limine_memmap_request memmap_request;
extern volatile struct limine_hhdm_request hhdm_request;

namespace {

constexpr uint64_t PAGE_SIZE = 4096;
constexpr size_t MAX_PAGES = 1024 * 1024;  // dukung sampai 4 GiB

// 1 bit per page: 1 = terpakai/terlarang, 0 = bebas
uint8_t bitmap[MAX_PAGES / 8];
uint64_t hhdm = 0;
size_t total = 0;
size_t used = 0;

bool is_used(size_t i)   { return bitmap[i / 8] & (1 << (i % 8)); }
void set_used(size_t i)  { bitmap[i / 8] |= (1 << (i % 8)); }
void set_free(size_t i)  { bitmap[i / 8] &= ~(1 << (i % 8)); }

}  // namespace

void memory_init() {
    auto* map = memmap_request.response;
    auto* offset = hhdm_request.response;
    if (map == nullptr || offset == nullptr) return;
    hhdm = offset->offset;

    // anggap semua terlarang dulu, baru buka yang USABLE
    memset(bitmap, 0xFF, sizeof(bitmap));
    total = 0;
    used = 0;

    for (uint64_t e = 0; e < map->entry_count; e++) {
        auto* entry = map->entries[e];
        if (entry->type != LIMINE_MEMMAP_USABLE) continue;

        for (uint64_t addr = entry->base;
             addr + PAGE_SIZE <= entry->base + entry->length;
             addr += PAGE_SIZE) {
            size_t i = addr / PAGE_SIZE;
            if (i == 0 || i >= MAX_PAGES) continue;  // page 0 tidak dipakai
            set_free(i);
            total++;
        }
    }
}

void* pmm_alloc_page() {
    for (size_t i = 0; i < MAX_PAGES; i++) {
        if (is_used(i)) continue;
        set_used(i);
        used++;
        return reinterpret_cast<void*>(i * PAGE_SIZE + hhdm);
    }
    return nullptr;
}

void* pmm_alloc_pages(size_t count) {
    size_t run = 0;
    for (size_t i = 0; i < MAX_PAGES && count > 0; i++) {
        run = is_used(i) ? 0 : run + 1;
        if (run < count) continue;
        size_t first = i + 1 - count;
        for (size_t j = first; j <= i; j++) set_used(j);
        used += count;
        return reinterpret_cast<void*>(first * PAGE_SIZE + hhdm);
    }
    return nullptr;
}

void pmm_free_page(void* page) {
    uint64_t virt = reinterpret_cast<uint64_t>(page);
    if (page == nullptr || virt < hhdm || virt % PAGE_SIZE != 0) return;
    size_t i = (virt - hhdm) / PAGE_SIZE;
    if (i >= MAX_PAGES || !is_used(i)) return;  // tolak double free
    set_free(i);
    used--;
}

size_t pmm_total_pages() { return total; }
size_t pmm_used_pages()  { return used; }
