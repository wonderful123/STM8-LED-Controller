#ifndef PWM_IADJ_H
#define PWM_IADJ_H

#include <stdint.h>

void pwm_iadj_init(uint32_t freq_hz);
void pwm_iadj_set_duty(uint16_t duty_ticks);
uint16_t pwm_iadj_get_period(void);

#endif
