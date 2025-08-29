#include "pwm_iadj.h"

#include <stm8s.h>

#include "config.h"

#define IADJ_PIN_PORT GPIOC
#define IADJ_PIN GPIO_PIN_6

static uint16_t iadj_period_ticks;

void pwm_iadj_init(uint32_t freq_hz) {
  GPIO_Init(IADJ_PIN_PORT, IADJ_PIN, GPIO_MODE_OUT_PP_LOW_FAST);
  uint32_t ticks = SYS_CLK_HZ / freq_hz;
  iadj_period_ticks = (ticks > 1U) ? (uint16_t)(ticks - 1U) : 1U;
  if (iadj_period_ticks > 0xFFFFU) iadj_period_ticks = 0xFFFFU;

  TIM1_DeInit();
  TIM1_TimeBaseInit(IADJ_TIM1_PRESCALER, TIM1_COUNTERMODE_UP, iadj_period_ticks,
                    0);
  // Example: full-scale duty 84% (see your original calculation)
  uint16_t iadj_full_scale = ((uint32_t)(iadj_period_ticks + 1) * 841) / 1000;

  TIM1_OC1Init(TIM1_OCMODE_PWM1, TIM1_OUTPUTSTATE_ENABLE,
               TIM1_OUTPUTNSTATE_DISABLE, iadj_full_scale, TIM1_OCPOLARITY_HIGH,
               TIM1_OCNPOLARITY_HIGH, TIM1_OCIDLESTATE_RESET,
               TIM1_OCNIDLESTATE_RESET);
  TIM1_OC1PreloadConfig(ENABLE);
  TIM1_ARRPreloadConfig(ENABLE);
  TIM1_Cmd(ENABLE);
  TIM1_CtrlPWMOutputs(ENABLE);
}

void pwm_iadj_set_duty(uint16_t duty_ticks) { TIM1_SetCompare1(duty_ticks); }

uint16_t pwm_iadj_get_period(void) { return iadj_period_ticks; }
