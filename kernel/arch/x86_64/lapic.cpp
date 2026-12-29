#include <stdint.h>
#include <link/limine.h>

// Limine menyalakan Local APIC dengan jalur LINT0 tertutup (masked), sehingga
// interrupt dari PIC (timer, keyboard) tidak sampai ke CPU. File ini membuka
// jalur itu ("virtual wire mode").

extern volatile struct limine_hhdm_request hhdm_request;  // milik kernel/core

namespace {

constexpr uint64_t PRESENT = 1, WRITABLE = 2, NO_CACHE = 0x18, LARGE = 0x80;
constexpr uint64_t ADDRESS = 0x000FFFFFFFFFF000;

// cadangan tabel halaman kalau alamat APIC belum terpetakan
alignas(4096) uint64_t spare[3][512];
int spare_used = 0;

uint64_t* table_at(uint64_t phys) {
    return reinterpret_cast<uint64_t*>(phys + hhdm_request.response->offset);
}

uint64_t* page_root() {
    uint64_t cr3;
    asm volatile("mov %%cr3, %0" : "=r"(cr3));
    return table_at(cr3 & ADDRESS);
}

// alamat virtual -> fisik
uint64_t physical(const void* pointer) {
    uint64_t virt = reinterpret_cast<uint64_t>(pointer);
    uint64_t* table = page_root();
    for (int shift = 39; ; shift -= 9) {
        uint64_t entry = table[(virt >> shift) & 511];
        if (shift == 12 || (entry & LARGE)) {
            uint64_t offset = (1ULL << shift) - 1;
            return (entry & ADDRESS & ~offset) | (virt & offset);
        }
        table = table_at(entry & ADDRESS);
    }
}

volatile uint32_t* map_mmio(uint64_t phys) {
    uint64_t virt = phys + hhdm_request.response->offset;
    uint64_t* table = page_root();
    for (int shift = 39; shift > 12; shift -= 9) {
        uint64_t& entry = table[(virt >> shift) & 511];
        if (!(entry & PRESENT)) entry = physical(spare[spare_used++]) | PRESENT | WRITABLE;
        if (entry & LARGE) return reinterpret_cast<volatile uint32_t*>(virt);
        table = table_at(entry & ADDRESS);
    }
    table[(virt >> 12) & 511] = phys | PRESENT | WRITABLE | NO_CACHE;
    asm volatile("invlpg (%0)" : : "r"(virt) : "memory");
    return reinterpret_cast<volatile uint32_t*>(virt);
}

}  // namespace

void lapic_enable_pic() {
    uint32_t low, high;
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(0x1B));
    if (!(low & (1u << 11))) return;  // APIC mati, PIC sudah langsung ke CPU

    if (low & (1u << 10)) {  // mode x2APIC: register diakses lewat MSR
        asm volatile("wrmsr" : : "a"(0x1FF), "d"(0), "c"(0x80F));
        asm volatile("wrmsr" : : "a"(0x700), "d"(0), "c"(0x835));
        return;
    }

    if (hhdm_request.response == nullptr) return;
    volatile uint32_t* lapic = map_mmio(low & 0xFFFFF000);
    lapic[0xF0 / 4] = 0x1FF;   // nyalakan APIC
    lapic[0x350 / 4] = 0x700;  // LINT0 = ExtINT, tidak di-mask
}
