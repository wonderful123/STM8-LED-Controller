#include <stm8s.h>

#include "adc.h"
#include "adc_filter.h"
#include "brightness_ramp.h"
#include "config.h"
#include "diag.h"
#include "diag_led_driver.h"
#include "dimming.h"
#include "gamma.h"
#include "perceptual_dimming.h"
#include "power_management.h"
#include "pwm_iadj.h"
#include "pwm_led.h"
#include "systick.h"

static adc_filter_t led_adc_filter;
static brightness_ramp_t led_ramp;

static void init_system_clock(void);
static void init_peripherals(void);
static void process_led_brightness(uint8_t log);

void setup(void) {
#if ENABLE_UART_LOGS
  diag_capture_reset_flags();
#endif

  init_system_clock();
  init_peripherals();

  adc_filter_reset(&led_adc_filter);

  brightness_ramp_init(&led_ramp, 0);

  enableInterrupts();

#if ENABLE_UART_LOGS
  diag_boot_log();
#endif
}

void loop(void) {
  // Get state of flags first, as calling systick_..._due() clears them.
  uint8_t fire_log = systick_log_due();
  uint8_t fire_fast = systick_fast_due();

  if (fire_fast) {
    // This block executes every FAST_SAMPLE_INTERVAL_MS.
    // This is the primary path for ADC reading, brightness calculation,
    // ramp target setting, and ramp stepping.
    power_manager_notify_activity();
    process_led_brightness(fire_log);  // Pass log status; logging will occur if
                                       // fire_log is also true
  } else if (fire_log) {
    // This block executes if a log tick occurred BUT NOT a fast tick.
    // This can happen if LOG_INTERVAL_MS is not a multiple of
    // FAST_SAMPLE_INTERVAL_MS. To maintain consistent ramp timing, we do NOT
    // call process_led_brightness() here because it would step the ramp at an
    // irregular interval. If logging of current (but not newly stepped) state
    // is required here, a separate mechanism or a modified
    // process_led_brightness would be needed.
    power_manager_notify_activity();  // Still notify activity for power
                                      // management
    // Optionally, log a more limited set of data if needed, without stepping
    // the ramp. For now, logging is tied to process_led_brightness calls.
  }

  // If neither a fast tick nor a log tick caused activity, run the power
  // manager slice. This preserves the original logic where
  // power_manager_run_slice() is called only if no other timed activities (fast
  // or log processing) occurred.
  if (!fire_fast && !fire_log) {
    power_manager_run_slice();
  }
}

static void init_system_clock(void) {
  CLK_HSIPrescalerConfig(CLK_PRESCALER_HSIDIV1);

  CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER1, ENABLE);  // IADJ
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER2, ENABLE);  // LED PWM
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_TIMER4, ENABLE);  // SysTick
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_ADC, ENABLE);
#if ENABLE_UART_LOGS
  CLK_PeripheralClockConfig(CLK_PERIPHERAL_UART1, ENABLE);
#endif
}
#include "uart.h"
static void init_peripherals(void) {
#if ENABLE_UART_LOGS
  uart_init();
#endif

  power_manager_init();
  adc_init();
  diag_led_driver_init();
  pwm_iadj_init();
  pwm_led_init();
  systick_init();
}

static void process_led_brightness(uint8_t log) {
  (void)log;  // Suppress unused parameter warning
  adc_raw_t raw = ADC_MAX_VALUE - adc_read_raw();
  adc_filtered_t filtered = adc_filter_sample(&led_adc_filter, raw);

  uint16_t brightness_16bit =
      ((uint32_t)filtered * 65535u + (ADC_MAX_VALUE / 2)) / ADC_MAX_VALUE;
  
  for (uint16_t i = 0; i < 20000; i++) {
    uint16_t j = i + 1;// Delay for debugging purposes
  }

  if (brightness_16bit != led_ramp.target_brightness) {
    brightness_ramp_set_target(
        &led_ramp, brightness_16bit,
        BRIGHTNESS_RAMP_TIME_MS / FAST_SAMPLE_INTERVAL_MS);
  }
  brightness_ramp_step(
      &led_ramp);  // Step the ramp regardless of whether the target changed

  // Convert 16-bit brightness to 6-bit for perceptual LUT (64 levels)
  uint8_t brightness_6bit = (uint8_t)((led_ramp.current_brightness * 63UL + 32768UL) / 65535UL);
  
  // Apply perceptual LUT-based dimming (includes gamma correction and optimal analog/PWM selection)
  perceptual_dimming_set_brightness(brightness_6bit);
}