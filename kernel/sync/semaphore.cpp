#include "link/semaphore.h"
#include "../process/internal.h"

void sem_init(Semaphore* s, int value) {
    s->value = value;
}

void sem_wait(Semaphore* s) {
    uint64_t flags = irq_save();
    if (s->value > 0)
        s->value = s->value - 1;
    else
        sched_block_on(s);   // token diserahkan langsung oleh sem_signal
    irq_restore(flags);
}

void sem_signal(Semaphore* s) {
    uint64_t flags = irq_save();
    if (!sched_wake_one(s))
        s->value = s->value + 1;
    irq_restore(flags);
}
