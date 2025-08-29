// systick.h
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdbool.h>
#include <stdint.h>

/** Configure Timer4 for 1ms interrupt and enable millisecond base clock. */
void systick_init(void);

/** Returns true if next “fast” (20ms) tick is due; clears flag. */
bool systick_fast_due(void);

/** Returns true if next “log” (500ms) tick is due; clears flag. */
bool systick_log_due(void);

/** Returns milliseconds since boot (wraps at 2^32). */
uint32_t systick_now(void);

#endif  // SYSTICK_H