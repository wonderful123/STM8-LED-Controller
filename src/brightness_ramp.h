#ifndef BRIGHTNESS_RAMP_H
#define BRIGHTNESS_RAMP_H

#include <stdint.h>

typedef struct {
  uint16_t current_brightness;
  uint16_t target_brightness;
  int32_t step_size;
  uint16_t steps_remaining;
  int32_t accumulator;
} brightness_ramp_t;

/**
 * Initialize the ramp with a starting brightness.
 */
void brightness_ramp_init(brightness_ramp_t *r, uint16_t initial_brightness);

/**
 * Set a new target brightness and the total number of steps for the transition.
 * @param r Pointer to the brightness_ramp_t struct.
 * @param target_brightness The desired final brightness level.
 * @param num_ramp_steps The total number of discrete steps the ramp will take
 * to transition from the current to the target brightness.
 * The duration of the ramp is (num_ramp_steps * call_interval_of_ramp_step).
 * For example, if brightness_ramp_step() is called every 5ms
 * and num_ramp_steps is 200, the ramp will take 1 second.
 */
void brightness_ramp_set_target(
    brightness_ramp_t *r, uint16_t target_brightness,
    uint16_t num_ramp_steps);

/**
 * Step the ramp forward by one increment.
 * Call this at your update rate (e.g., every ms or every control tick).
 */
void brightness_ramp_step(brightness_ramp_t *r);

#endif
