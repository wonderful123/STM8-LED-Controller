// src/pwm_iadj.h
#ifndef PWM_IADJ_H
#define PWM_IADJ_H

#include <stdint.h>

#include "power_management.h"

/**
 * Status codes returned by pwm_iadj_init().
 */
typedef enum {
  PWM_IADJ_OK = 0,
  PWM_IADJ_ERR_FREQUENCY_INVALID,
  PWM_IADJ_ERR_OVER_CURRENT
} pwm_iadj_status_t;

/**
 * Initialize IADJ current-set PWM output (TIM1 CH1, PC6).
 *
 * @param freq_hz    Desired PWM frequency in Hertz.
 * @param current_mA Desired LED current in milliamps.
 * @return           PWM_IADJ_OK on success;
 *                   PWM_IADJ_ERR_FREQUENCY_INVALID if freq_hz out of range;
 *                   PWM_IADJ_ERR_OVER_CURRENT if current_mA was clamped.
 */
pwm_iadj_status_t pwm_iadj_init(uint32_t freq_hz, uint16_t current_mA);

#endif  // PWM_IADJ_H
