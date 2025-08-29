// pwm_iadj.c

#include "pwm_iadj.h"

#include "config.h"
#include "stm8s_gpio.h"
#include "stm8s_tim1.h"

#define IADJ_PIN_PORT GPIOC
#define IADJ_PIN GPIO_PIN_6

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

pwm_iadj_status_t pwm_iadj_init(void) {
  GPIO_Init(IADJ_PIN_PORT, IADJ_PIN, GPIO_MODE_OUT_PP_LOW_FAST);
  TIM1_DeInit();

  TIM1_TimeBaseInit(IADJ_TIM1_PRESCALER, TIM1_COUNTERMODE_UP,
                    IADJ_PWM_PERIOD_TICKS, 0);
  TIM1_OC1Init(TIM1_OCMODE_PWM1, TIM1_OUTPUTSTATE_ENABLE,
               TIM1_OUTPUTNSTATE_DISABLE, 0, TIM1_OCPOLARITY_HIGH,
               TIM1_OCNPOLARITY_HIGH, TIM1_OCIDLESTATE_RESET,
               TIM1_OCNIDLESTATE_RESET);
  TIM1_OC1PreloadConfig(ENABLE);
  TIM1_ARRPreloadConfig(ENABLE);
  TIM1_Cmd(ENABLE);
  TIM1_CtrlPWMOutputs(ENABLE);

  power_manager_register_callbacks(pwm_iadj_pre_sleep, pwm_iadj_post_wakeup);
  return PWM_IADJ_OK;
}

void pwm_iadj_set(uint16_t value_16bit) {
  uint16_t compare_value =
      ((uint32_t)value_16bit * IADJ_TICKS_FOR_MAX_BRIGHTNESS) / 65535U;
  TIM1_SetCompare1(compare_value);
}

uint16_t pwm_iadj_get_period(void) { return IADJ_PWM_PERIOD_TICKS; }
