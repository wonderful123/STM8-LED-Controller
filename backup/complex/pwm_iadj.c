// src/pwm_iadj.c
#include "pwm_iadj.h"

#include "config.h"
#include "stm8s_gpio.h"
#include "stm8s_tim1.h"

#define IADJ_PIN_PORT GPIOC
#define IADJ_PIN GPIO_PIN_6

// Pre-/post- sleep callbacks
static void pwm_iadj_pre_sleep(PowerState_t from, PowerState_t to) {
  (void)from;
  (void)to;
  TIM1_Cmd(DISABLE);
}
static void pwm_iadj_post_wakeup(PowerState_t from, PowerState_t to) {
  (void)from;
  (void)to;
  TIM1_Cmd(ENABLE);
}

/**
 * Convert the desired LED current into a duty cycle value for TIM1.
 *
 * Full-scale duty (100% current) is not 100% PWM — it's ~84.1%.
 * This accounts for:
 *   - 3.3V logic level PWM
 *   - Voltage divider (3.3k / 2.7k) scaling to ~1.485V max
 *   - AL8871Q CTRL pin expecting max 1.25V for full brightness
 *
 * So: 1.25V / 1.485V ≈ 0.841 (or 84.1% max duty)
 */
static inline uint16_t iadj_calc_duty(uint16_t period, uint16_t current_mA) {
  uint16_t full_scale = ((uint32_t)(period + 1) * 841U) / 1000U;
  return ((uint32_t)current_mA * full_scale) / IADJ_MAX_CURRENT_MA;
}

pwm_iadj_status_t pwm_iadj_init(uint32_t freq_hz, uint16_t current_mA) {
  pwm_iadj_status_t status = PWM_IADJ_OK;

  // Configure output pin
  GPIO_Init(IADJ_PIN_PORT, IADJ_PIN, GPIO_MODE_OUT_PP_LOW_FAST);
  TIM1_DeInit();

  // Clamp current to safe bounds
  if (current_mA > IADJ_SAFE_MAX_CURRENT_MA) {
    current_mA = IADJ_SAFE_MAX_CURRENT_MA;
    status = PWM_IADJ_ERR_OVER_CURRENT;
  } else if (current_mA < IADJ_SAFE_MIN_CURRENT_MA) {
    current_mA = IADJ_SAFE_MIN_CURRENT_MA;
    status = PWM_IADJ_ERR_OVER_CURRENT;
  }

  // Compute timer period
  uint32_t raw_period = SYS_CLK_HZ / freq_hz;
  if (raw_period < 2 || raw_period > 0x10000UL) {
    return PWM_IADJ_ERR_FREQUENCY_INVALID;
  }
  uint16_t period = (uint16_t)(raw_period - 1);

  // Compute duty cycle
  uint16_t duty = iadj_calc_duty(period, current_mA);
  if (duty > period) {
    duty = period;
  }

  // Timer1 PWM setup
  TIM1_TimeBaseInit(IADJ_TIM1_PRESCALER, TIM1_COUNTERMODE_UP, period, 0);
  TIM1_OC1Init(TIM1_OCMODE_PWM1, TIM1_OUTPUTSTATE_ENABLE,
               TIM1_OUTPUTNSTATE_DISABLE, duty, TIM1_OCPOLARITY_HIGH,
               TIM1_OCNPOLARITY_HIGH, TIM1_OCIDLESTATE_RESET,
               TIM1_OCNIDLESTATE_RESET);
  TIM1_OC1PreloadConfig(ENABLE);
  TIM1_ARRPreloadConfig(ENABLE);
  TIM1_Cmd(ENABLE);
  TIM1_CtrlPWMOutputs(ENABLE);

  // Auto-register power-management callbacks
  power_manager_register_callbacks(pwm_iadj_pre_sleep, pwm_iadj_post_wakeup);

  return status;
}
