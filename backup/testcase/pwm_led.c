#include "pwm_led.h"

#include <stm8s.h>

#include "config.h"

#define LED_PIN_PORT GPIOC
#define LED_PIN GPIO_PIN_5

static uint16_t led_period_ticks;

void pwm_led_init(uint32_t freq_hz) {
  GPIO_Init(LED_PIN_PORT, LED_PIN, GPIO_MODE_OUT_PP_HIGH_FAST);
  uint32_t ticks = SYS_CLK_HZ / freq_hz;
  led_period_ticks = (ticks > 1U) ? (uint16_t)(ticks - 1U) : 1U;
  if (led_period_ticks > 0xFFFFU) led_period_ticks = 0xFFFFU;

  TIM2_DeInit();
  TIM2_TimeBaseInit(TIM2_PRESCALER_1, led_period_ticks);
  TIM2_OC1Init(TIM2_OCMODE_PWM1, TIM2_OUTPUTSTATE_ENABLE, 0U,
               TIM2_OCPOLARITY_LOW);
  TIM2_OC1PreloadConfig(ENABLE);
  TIM2_ARRPreloadConfig(ENABLE);
  TIM2_Cmd(ENABLE);
}

void pwm_led_set_duty(uint16_t duty_ticks) { TIM2_SetCompare1(duty_ticks); }

uint16_t pwm_led_get_period(void) { return led_period_ticks; }
