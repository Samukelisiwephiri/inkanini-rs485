#ifndef INKANINI_WATCHDOG_H
#define INKANINI_WATCHDOG_H

#include <stdint.h>

void watchdog_init(void);
void watchdog_reset(void);
void relay_trip(void);
void relay_reset(void);
void strike_record(void);
uint8_t strike_count_get(void);

#endif
