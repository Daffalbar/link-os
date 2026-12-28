#pragma once

struct Semaphore {
    volatile int value;
};

void sem_init(Semaphore* s, int value);
void sem_wait(Semaphore* s);     // jangan dipanggil dari interrupt handler
void sem_signal(Semaphore* s);
