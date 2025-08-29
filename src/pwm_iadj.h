// pwm_iadj.h

#ifndef PWM_IADJ_H
#define PWM_IADJ_H

#include <stdint.h>

#include "power_management.h"

typedef enum {
  PWM_IADJ_OK = 0,
  PWM_IADJ_ERR_FREQUENCY_INVALID
} pwm_iadj_status_t;

pwm_iadj_status_t pwm_iadj_init(void);

void pwm_iadj_set(uint16_t value_16bit);

uint16_t pwm_iadj_get_period(void);

#endif
