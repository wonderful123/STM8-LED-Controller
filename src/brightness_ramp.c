#include "brightness_ramp.h"  // Assumed to contain brightness_ramp_t definition

#include <stdint.h>  // For explicit integer types like uint16_t, int32_t

void brightness_ramp_init(brightness_ramp_t *r, uint16_t initial_brightness) {
  r->current_brightness = initial_brightness;
  r->target_brightness = initial_brightness;
  r->step_size = 0;
  r->steps_remaining = 0;
  r->accumulator = 0;
}

void brightness_ramp_set_target(brightness_ramp_t *r,
                                uint16_t target_brightness,
                                uint16_t max_steps) {
  int32_t diff = (int32_t)target_brightness - (int32_t)r->current_brightness;
  r->accumulator = 0;
  r->target_brightness = target_brightness;

  if (diff == 0) {
    r->step_size = 0;
    r->steps_remaining = 0;
    return;
  }

  uint32_t steps = max_steps ? max_steps : 1;

  // Q16.16 step_size with 64-bit intermediate to avoid overflow:
  r->step_size = (int32_t)(((int64_t)diff << 16) / (int64_t)steps);
  r->steps_remaining = (uint16_t)steps;
}

void brightness_ramp_step(brightness_ramp_t *r) {
  if (r->steps_remaining == 0) return;
  r->steps_remaining--;

  if (r->steps_remaining == 0) {
    r->current_brightness = r->target_brightness;
    r->step_size = 0;
    r->accumulator = 0;
  } else {
    r->accumulator += r->step_size;
    r->current_brightness = (uint16_t)((int32_t)r->current_brightness +
                                       ((r->accumulator + 32768) >> 16));
    r->accumulator &= 0xFFFF;  // Keep fractional part
  }
}