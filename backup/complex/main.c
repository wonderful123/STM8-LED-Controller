#include <stm8s.h>

#include "adc.h"
#include "adc_filter.h"
#include "config.h"
#include "diag.h"
#include "diag_led_driver.h"
#include "power_management.h"
#include "pwm_iadj.h"
#include "pwm_led.h"
#include "systick.h"
#include "uart.h"

// ==============================
// Forward Declarations
// ==============================
static void init_system_clock(void);
static void init_peripherals(void);
static void process_led_brightness(uint8_t log);

// ==============================
// Internal Filter State
// ==============================
static adc_filter_t led_adc_filter;

// ==============================
// Arduino Framework Entry Points
// ==============================

void setup(void) {
#if ENABLE_UART_LOGS
  diag_capture_reset_flags();
#endif

  init_system_clock();
  init_peripherals();

  // Reset dynamic control state
  adc_filter_reset(&led_adc_filter);

  enableInterrupts();

#if ENABLE_UART_LOGS
  diag_boot_log();
#endif
}

void loop(void) {
  uint8_t do_log = systick_log_due();
  uint8_t do_fast = systick_fast_due();
  if (do_fast || do_log) {
    power_manager_notify_activity();
    process_led_brightness(do_log);
  } else {
    process_led_brightness(do_log);
    power_manager_run_slice();
  }
}

// ==============================
// Init Functions
// ==============================

static void init_system_clock(void) {
  CLK_HSIPrescalerConfig(CLK_PRESCALER_HSIDIV1);

  CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER1, ENABLE);  // IADJ
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER2, ENABLE);  // LED
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER4, ENABLE);  // Systick
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_ADC, ENABLE);
#if ENABLE_UART_LOGS
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_UART1, ENABLE);
#endif
}

static void init_peripherals(void) {
#if ENABLE_UART_LOGS
  uart_init();
#endif

  power_manager_init();
  adc_init();
  diag_led_driver_init();
  pwm_iadj_init(IADJ_PWM_FREQ_HZ, IADJ_TARGET_CURRENT_MA);
  pwm_led_init(LED_PWM_FREQUENCY_HZ);
  systick_init();
}

// ==============================
// LED Brightness Processing
// ==============================

static void process_led_brightness(uint8_t log) {
  adc_raw_t raw = ADC_MAX_VALUE - adc_read_raw();
  adc_filtered_t filtered = adc_filter_sample(&led_adc_filter, raw);
  uint16_t duty = pwm_led_apply_control(filtered);

#if ENABLE_UART_LOGS
  if (log) {
    diag_log_sample(raw, filtered, duty, pwm_led_get_period());
  }
#endif
}
