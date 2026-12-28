#include "link/process.h"
#include "link/semaphore.h"
#include "internal.h"

// Milik modul B (timer.h)
void timer_on_tick(void (*callback)());

extern "C" void context_switch(uint64_t* old_rsp, uint64_t new_rsp);

namespace {

constexpr int MAX_PROC = 16;
constexpr int STACK_SIZE = 16 * 1024;
constexpr int QUANTUM = 5;          // tick; 50 ms jika timer 100 Hz
constexpr int IDLE = 1;             // slot thread idle

enum State { UNUSED, READY, RUNNING, BLOCKED };

struct PCB {
    int pid;
    State state;
    uint64_t rsp;
    void (*entry)();
    uint64_t start_flags;
    char name[16];
    Semaphore* waiting_on;
    uint64_t wait_order;            // untuk antrean FIFO semaphore
    Semaphore* granted;             // token diberikan, belum dipakai
};

PCB table[MAX_PROC];
// Stack statis: tidak bergantung pada kmalloc milik modul C.
alignas(16) uint8_t stacks[MAX_PROC][STACK_SIZE];

int current = 0;
int next_pid = 0;
int ticks_used = 0;
uint64_t wait_counter = 0;
bool ready = false;

void copy_name(char* dst, const char* src) {
    int i = 0;
    for (; i < 15 && src[i]; i++) dst[i] = src[i];
    dst[i] = '\0';
}

// Round Robin. Wajib dipanggil dengan interrupt mati.
void schedule() {
    int next = -1;
    for (int i = 1; i <= MAX_PROC; i++) {
        int s = (current + i) % MAX_PROC;
        if (s != IDLE && table[s].state == READY) { next = s; break; }
    }
    if (next < 0) {
        if (table[current].state == RUNNING) return;  // tidak ada saingan
        next = IDLE;                                   // semua tidur
    }

    int prev = current;
    if (table[prev].state == RUNNING) table[prev].state = READY;
    table[next].state = RUNNING;
    current = next;
    ticks_used = 0;
    if (next != prev) context_switch(&table[prev].rsp, table[next].rsp);
}

// Titik awal setiap thread baru.
void thread_start() {
    irq_restore(table[current].start_flags);
    table[current].entry();
    proc_exit();
}

void setup(int slot, const char* name, void (*entry)(), uint64_t flags) {
    PCB& p = table[slot];
    p = PCB{};
    p.pid = next_pid++;
    p.entry = entry;
    p.start_flags = flags;
    copy_name(p.name, name);

    uint64_t* sp = reinterpret_cast<uint64_t*>(stacks[slot] + STACK_SIZE);
    *--sp = 0;                                        // alignment ABI
    *--sp = reinterpret_cast<uint64_t>(thread_start); // dipakai oleh ret
    for (int i = 0; i < 6; i++) *--sp = 0;            // rbp, rbx, r12-r15
    p.rsp = reinterpret_cast<uint64_t>(sp);
    p.state = READY;
}

void idle_main() {
    for (;;) {
        uint64_t flags;
        asm volatile("pushfq; popq %0" : "=r"(flags));
        if (flags & (1u << 9)) asm volatile("hlt");
        proc_yield();
    }
}

void on_tick() {
    if (!ready) return;
    uint64_t flags = irq_save();
    if (++ticks_used >= QUANTUM) schedule();
    irq_restore(flags);
}

}  // namespace

void proc_init() {
    uint64_t flags = irq_save();
    // Slot 0: alur yang sedang berjalan (nantinya shell), pakai stack boot.
    table[0] = PCB{};
    table[0].pid = next_pid++;
    table[0].state = RUNNING;
    copy_name(table[0].name, "shell");
    setup(IDLE, "idle", idle_main, flags);
    ready = true;
    timer_on_tick(on_tick);
    irq_restore(flags);
}

int proc_create(const char* name, void (*entry)()) {
    if (!ready || !name || !entry) return -1;
    uint64_t flags = irq_save();
    int pid = -1;
    for (int i = 2; i < MAX_PROC; i++) {
        if (table[i].state == UNUSED) {
            setup(i, name, entry, flags);
            pid = table[i].pid;
            break;
        }
    }
    irq_restore(flags);
    return pid;
}

void proc_exit() {
    irq_save();
    // Aman dipakai ulang: interrupt mati sampai kita pindah stack.
    table[current].state = UNUSED;
    schedule();
    for (;;) {}   // tidak pernah sampai sini
}

int proc_kill(int pid) {
    uint64_t flags = irq_save();
    int result = -1;
    for (int i = 2; i < MAX_PROC; i++) {   // shell dan idle tidak bisa di-kill
        if (table[i].state != UNUSED && table[i].pid == pid) {
            if (i == current) proc_exit();
            table[i].state = UNUSED;
            // Sudah dibangunkan tapi belum jalan: kembalikan tokennya.
            if (table[i].granted) sem_signal(table[i].granted);
            result = 0;
            break;
        }
    }
    irq_restore(flags);
    return result;
}

void proc_yield() {
    if (!ready) return;
    uint64_t flags = irq_save();
    schedule();
    irq_restore(flags);
}

void proc_list(void (*visit)(int, const char*, const char*)) {
    static const char* const names[] = {"unused", "ready", "running", "blocked"};
    for (int i = 0; i < MAX_PROC; i++) {
        uint64_t flags = irq_save();
        PCB copy = table[i];      // salin, lalu cetak di luar critical section
        irq_restore(flags);
        if (copy.state != UNUSED) visit(copy.pid, copy.name, names[copy.state]);
    }
}

void sched_block_on(Semaphore* s) {
    PCB& p = table[current];
    p.waiting_on = s;
    p.wait_order = ++wait_counter;
    p.state = BLOCKED;
    schedule();
    p.granted = nullptr;          // token sudah diterima
}

bool sched_wake_one(Semaphore* s) {
    PCB* best = nullptr;
    for (PCB& p : table)
        if (p.state == BLOCKED && p.waiting_on == s &&
            (!best || p.wait_order < best->wait_order))
            best = &p;
    if (!best) return false;
    best->waiting_on = nullptr;
    best->granted = s;
    best->state = READY;
    return true;
}
