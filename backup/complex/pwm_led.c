#include "pwm_led.h"

#include <stdint.h>

#include "config.h"
#include "power_management.h"
#include "stm8s_gpio.h"
#include "stm8s_tim2.h"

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
  power_manager_register_callbacks(pwm_led_pre_sleep, pwm_led_post_wakeup);
  pwm_led_reset();
}

void pwm_led_reset(void) { pwm_led_set_duty(0U); }

uint16_t pwm_led_get_period(void) { return led_period_ticks; }

void pwm_led_set_duty(uint16_t duty_ticks) { TIM2_SetCompare1(duty_ticks); }

uint16_t pwm_led_apply_control(uint16_t adc_val) {
  if (adc_val > ADC_MAX_VALUE) adc_val = ADC_MAX_VALUE;
  uint16_t duty = ((uint32_t)adc_val * led_period_ticks) / ADC_MAX_VALUE;
  pwm_led_set_duty(duty);
  return duty;
}

static void pwm_led_pre_sleep(PowerState_t from, PowerState_t to) {
  (void)from;
  (void)to;
  TIM2_Cmd(DISABLE);
}

static void pwm_led_post_wakeup(PowerState_t from, PowerState_t to) {
  (void)from;
  (void)to;
  TIM2_Cmd(ENABLE);
}
