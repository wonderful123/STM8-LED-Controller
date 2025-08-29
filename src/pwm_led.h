// pwm_led.h

#ifndef PWM_LED_H
#define PWM_LED_H

#include <stdint.h>

void pwm_led_init(void);  // No freq arg

void pwm_led_set(uint16_t value_16bit);

uint16_t pwm_led_get_resolution(void);

uint16_t pwm_led_get(void);

#endif
