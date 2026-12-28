#include "link/demo.h"
#include "link/process.h"
#include "link/semaphore.h"
#include "link/terminal.h"   // milik modul A
#include "../process/internal.h"

namespace {

void print_line(const char* label, unsigned value) {
    char num[12];
    int i = 11;
    num[i] = '\0';
    do { num[--i] = '0' + value % 10; value /= 10; } while (value);

    uint64_t flags = irq_save();   // satu baris tidak boleh terpotong
    term_write(label);
    term_write(&num[i]);
    term_write("\n");
    irq_restore(flags);
}

void delay() {
    for (unsigned i = 0; i < 20000000; i++) asm volatile("pause");
}

void worker(const char* label) {
    // Tanpa yield: output berselang-seling membuktikan preemption.
    for (unsigned i = 1; i <= 5; i++) { print_line(label, i); delay(); }
    for (;;) proc_yield();   // tetap hidup untuk dicoba dengan ps dan kill
}
void worker_a() { worker("thread A: "); }
void worker_b() { worker("thread B: "); }
void worker_c() { worker("thread C: "); }

constexpr int SIZE = 4;
constexpr unsigned ITEMS = 20;
unsigned buffer[SIZE];
int head, tail;
Semaphore empty_slots, full_slots, mutex;
volatile bool running = false;

void producer() {
    for (unsigned item = 1; item <= ITEMS; item++) {
        sem_wait(&empty_slots);
        sem_wait(&mutex);
        buffer[tail] = item;
        tail = (tail + 1) % SIZE;
        sem_signal(&mutex);
        sem_signal(&full_slots);
    }
}

void consumer() {
    unsigned sum = 0;
    for (unsigned n = 0; n < ITEMS; n++) {
        sem_wait(&full_slots);
        sem_wait(&mutex);
        unsigned item = buffer[head];
        head = (head + 1) % SIZE;
        sem_signal(&mutex);
        sem_signal(&empty_slots);
        sum += item;
        print_line("consume ", item);
    }
    print_line("total (harus 210): ", sum);
    running = false;
}

}  // namespace

void demo_threads_start() {
    proc_create("worker-a", worker_a);
    proc_create("worker-b", worker_b);
    proc_create("worker-c", worker_c);
}

void demo_producer_consumer_start() {
    if (running) return;
    running = true;
    head = tail = 0;
    sem_init(&empty_slots, SIZE);
    sem_init(&full_slots, 0);
    sem_init(&mutex, 1);
    proc_create("consumer", consumer);
    proc_create("producer", producer);
}
