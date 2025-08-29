// pwm_led.c

#include "pwm_led.h"

#include "config.h"
#include "stm8s_gpio.h"
#include "stm8s_tim2.h"

#define LED_PORT GPIOC
#define LED_PIN GPIO_PIN_5

static uint16_t pwm_last_ticks = 0;

void pwm_led_init(void) {
  GPIO_Init(LED_PORT, LED_PIN, GPIO_MODE_OUT_PP_HIGH_FAST);

  TIM2_DeInit();
  TIM2_TimeBaseInit(TIM2_PRESCALER_1, LED_PWM_PERIOD_TICKS);
  TIM2_OC1Init(TIM2_OCMODE_PWM1, TIM2_OUTPUTSTATE_ENABLE, 0u,
               TIM2_OCPOLARITY_LOW);
  TIM2_OC1PreloadConfig(ENABLE);
  TIM2_ARRPreloadConfig(ENABLE);
  TIM2_Cmd(ENABLE);

  // Initialize LED driver with one PWM cycle at max
  // Without this the LED will not turn on at low brightnesses
  TIM2_SetCompare1(LED_PWM_PERIOD_TICKS);
  while (!TIM2_GetFlagStatus(TIM2_FLAG_UPDATE));
  TIM2_ClearFlag(TIM2_FLAG_UPDATE);
  TIM2_SetCompare1(100);
}

void pwm_led_set(uint16_t value_16bit) {
  const uint16_t max = LED_PWM_PERIOD_TICKS;
  uint16_t ticks = ((uint32_t)value_16bit * max) / 65535;

  if (ticks > max) ticks = max;
  pwm_last_ticks = ticks;

  TIM2_SetCompare1(ticks);
}

uint16_t pwm_led_get_resolution(void) { return LED_PWM_PERIOD_TICKS; }
uint16_t pwm_led_get(void) { return pwm_last_ticks; }
