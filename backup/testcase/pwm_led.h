#ifndef PWM_LED_H
#define PWM_LED_H

#include <stdint.h>

void pwm_led_init(uint32_t freq_hz);
void pwm_led_set_duty(uint16_t duty_ticks);
uint16_t pwm_led_get_period(void);

#endif
