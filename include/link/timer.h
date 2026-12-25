
#ifndef LINK_TIMER_H
#define LINK_TIMER_H

#include <stdint.h>

void timer_init(unsigned hz);
uint64_t timer_ticks();
void timer_on_tick(void (*callback)());

#endif
