#include <stdint.h>

#include "config.h"
#include "pwm_iadj.h"
#include "pwm_led.h"

// percent of threshold to use as blend window (e.g. 10%)
#define HYBRID_BLEND_PERCENT 10

// computed values
#define ANALOG_THRESHOLD_VALUE ((65535UL * ANALOG_THRESHOLD_PERCENT) / 100)
#define BLEND_RANGE ((ANALOG_THRESHOLD_VALUE * HYBRID_BLEND_PERCENT) / 100)
#define BLEND_START (ANALOG_THRESHOLD_VALUE - BLEND_RANGE)
#define BLEND_END (ANALOG_THRESHOLD_VALUE + BLEND_RANGE)

void set_brightness(uint16_t brightness) {
  if (brightness < BLEND_START) {
    // pure PWM region
    pwm_iadj_set(ANALOG_THRESHOLD_VALUE);
    uint32_t pwm =
        ((uint32_t)brightness * 65535UL + BLEND_START / 2) / BLEND_START;
    pwm_led_set((uint16_t)pwm);

  } else if (brightness > BLEND_END) {
    // pure analog region
    pwm_iadj_set(brightness);
    pwm_led_set(65535UL);

  } else {
    // blend region: cross-fade analog current ↑ and PWM duty ↑
    uint32_t pos = brightness - BLEND_START;   // 0 .. (2*BLEND_RANGE)
    uint32_t denom = BLEND_END - BLEND_START;  // = 2*BLEND_RANGE

    // analog: from ANALOG_THRESHOLD_VALUE → BLEND_END
    uint32_t analog =
        ANALOG_THRESHOLD_VALUE +
        (((uint32_t)(brightness - ANALOG_THRESHOLD_VALUE) * pos + denom / 2) /
         denom);

    // pwm: from PWM at BLEND_START → full on
    uint32_t p_start =
        ((uint32_t)BLEND_START * 65535UL + ANALOG_THRESHOLD_VALUE / 2) /
        ANALOG_THRESHOLD_VALUE;
    uint32_t pwm = p_start + ((pos * (65535UL - p_start) + denom / 2) / denom);

    pwm_iadj_set((uint16_t)analog);
    pwm_led_set((uint16_t)pwm);
  }
}
