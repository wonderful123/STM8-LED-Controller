#include "perceptual_dimming.h"
#include "perceptual_lut.h"
#include "pwm_iadj.h"
#include "pwm_led.h"

void perceptual_dimming_set_brightness(uint8_t input_level) {
    // Clamp input to valid range
    if (input_level >= PERCEPTUAL_LUT_SIZE) {
        input_level = PERCEPTUAL_LUT_SIZE - 1;
    }
    
    // Get optimal analog/PWM combination from LUT
    const perceptual_lut_entry_t* entry = &perceptual_lut[input_level];
    
    // Apply the optimal settings
    pwm_iadj_set(entry->analog_value);
    pwm_led_set(entry->pwm_value);
}

const perceptual_lut_entry_t* perceptual_lut_get_entry(uint8_t input_level) {
    if (input_level >= PERCEPTUAL_LUT_SIZE) {
        input_level = PERCEPTUAL_LUT_SIZE - 1;
    }
    return &perceptual_lut[input_level];
}