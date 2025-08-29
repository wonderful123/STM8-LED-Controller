#ifndef PWM_LED_H
#define PWM_LED_H

#include <stdint.h>

#include "power_management.h"

/**
 * @file pwm_led.h
 * @brief LED PWM control (linear, no gamma).
 */

void pwm_led_init(uint32_t freq_hz);
void pwm_led_reset(void);
uint16_t pwm_led_get_period(void);
void pwm_led_set_duty(uint16_t duty_ticks);

/**
 * @brief Convert ADC value directly to duty cycle and apply.
 */
uint16_t pwm_led_apply_control(uint16_t adc_val);

static void pwm_led_pre_sleep(PowerState_t from, PowerState_t to);
static void pwm_led_post_wakeup(PowerState_t from, PowerState_t to);

#endif  // PWM_LED_H
