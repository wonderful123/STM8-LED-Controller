#include <stm8s.h>

#include "adc.h"
#include "adc_filter.h"
#include "config.h"
#include "pwm_iadj.h"
#include "pwm_led.h"

static adc_filter_t led_adc_filter;

void setup(void);
void loop(void);

#include "gamma_table.h"

static uint16_t gamma_correct(uint16_t adc_val) {
  uint16_t table_range = GAMMA_TABLE_SIZE - 1;
  uint32_t scaled = ((uint32_t)adc_val * table_range);
  uint16_t idx = scaled / 1023;
  if (idx >= table_range) idx = table_range;
  uint16_t low = gamma_table[idx];
  uint16_t high = gamma_table[idx + 1];
  uint16_t frac = scaled % 1023;
  uint32_t interp = (uint32_t)(high - low) * frac;
  return low + (uint16_t)(interp / 1023);
}

void setup(void) {
  CLK_HSIPrescalerConfig(CLK_PRESCALER_HSIDIV1);

  pwm_iadj_init(IADJ_PWM_FREQ_HZ);
  pwm_led_init(LED_PWM_FREQUENCY_HZ);

  adc_init();
  adc_filter_reset(&led_adc_filter);

  // Set IADJ to 84.1% for max current
  uint16_t iadj_duty = ((uint32_t)(pwm_iadj_get_period() + 1) * 841) / 1000;
  pwm_iadj_set_duty(iadj_duty);
}

#define LED_MIN_VISIBLE_DUTY 4
void loop(void) {
  adc_raw_t raw = adc_read_raw();
  adc_filtered_t filtered = adc_filter_sample(&led_adc_filter, raw);

  uint16_t gamma_val = gamma_correct(filtered);

  uint16_t led_duty =
      ((uint32_t)gamma_val * pwm_led_get_period()) / GAMMA_SCALE_MAX;
  // Fix: enforce minimum duty for any nonzero gamma
  if (led_duty < LED_MIN_VISIBLE_DUTY && gamma_val > 0)
    led_duty = LED_MIN_VISIBLE_DUTY;

  pwm_led_set_duty(led_duty);
}
