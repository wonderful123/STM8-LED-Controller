#include "diag.h"

#if ENABLE_UART_LOGS

#include <stdbool.h>
#include <stddef.h>
#include <stm8s.h>

#include "config.h"
#include "diag_led_driver.h"
#include "systick.h"
#include "uart.h"

#define RST_FLAGS \
  X(0x20, "PORF") \
  X(0x40, "PINF") \
  X(0x10, "EMCF") \
  X(0x08, "ILLOPF") X(0x04, "IWDGF") X(0x02, "WWDGF") X(0x01, "SWIMF")

static const uint16_t UNIQUE_ID_ADDR_BASE = 0x4860;
static const uint8_t UNIQUE_ID_LENGTH = 12;
static const uint16_t CPU_ID_ADDR_HIGH = 0x486E;
static const uint16_t CPU_ID_ADDR_LOW = 0x486F;

static uint8_t s_reset_flags = 0;

void diag_capture_reset_flags(void) {
  s_reset_flags = RST->SR;
  RST->SR = 0x00;
}

uint8_t diag_get_reset_flags(void) { return s_reset_flags; }

void diag_boot_log(void) {
  const uint16_t id = ((uint16_t)FLASH_ReadByte(CPU_ID_ADDR_HIGH) << 8) |
                      FLASH_ReadByte(CPU_ID_ADDR_LOW);

  const char *name = (id == 0x1003)   ? "STM8S003F3"
                     : (id == 0x1013) ? "STM8S103F3"
                                      : "Unknown MCU";

  const timer_ticks_t period = (SYS_CLK_HZ / IADJ_PWM_FREQ_HZ) - 1;
  const uint16_t full_duty = ((uint32_t)(period + 1) * 841U) / 1000U;
  const uint16_t target_duty =
      ((uint32_t)IADJ_MAX_CURRENT_MA * full_duty) / IADJ_MAX_CURRENT_MA;

  uart_print_str("=========================\r\n");
  uart_print_str("• Device      : ");
  uart_print_str(name);
  uart_print_str(" (ID=0x");
  uart_print_uint(id, 16, 4);
  uart_print_str(")\r\n");

  uart_print_str("• UART        : ");
  uart_print_uint(UART_BAUD, 10, 0);
  uart_print_str("\r\n");

  uart_print_str("• ADC Input   : 10-bit, ");
  uart_print_uint(FAST_SAMPLE_INTERVAL_MS, 10, 0);
  uart_print_str(" ms interval\r\n");

  uart_print_str("• PWM IADJ    : ");
  uart_print_uint(IADJ_PWM_FREQ_HZ / 1000, 10, 0);
  uart_print_str("kHz@");
  uart_print_percent(target_duty, period + 1);
  uart_print_str(" Target: ");
  uart_print_uint(IADJ_MAX_CURRENT_MA, 10, 0);
  uart_print_str("mA\r\n");

  uart_print_str("• PWM LED     : ");
  if (LED_PWM_FREQUENCY_HZ % 1000 == 0) {
    uart_print_uint(LED_PWM_FREQUENCY_HZ / 1000, 10, 0);
    uart_print_str("kHz\r\n");
  } else {
    uart_print_uint(LED_PWM_FREQUENCY_HZ, 10, 0);
    uart_print_str("Hz\r\n");
  }

  uart_print_str("• Timer4      : 1 ms system tick\r\n");

  uart_print_str("• Reset Cause : ");
#define X(f, s)              \
  if (s_reset_flags & (f)) { \
    uart_print_str(s);       \
    uart_putc(' ');          \
  }
  RST_FLAGS
#undef X
  uart_print_str(" (0x");
  uart_print_uint(s_reset_flags, 16, 2);
  uart_print_str(")\r\n");

  uart_print_str("• LED Driver  : FAULT=");
  uart_print_str(diag_led_driver_fault_active() ? "DETECTED" : "NONE");
  uart_print_str(", STATUS=");
  uart_print_str(diag_led_driver_status_abnormal() ? "ABNORMAL" : "OK");
  uart_print_str("\r\n");

  uart_print_str("• UNIQUE_ID   : ");
  for (uint8_t i = 0; i < UNIQUE_ID_LENGTH; ++i) {
    uart_print_uint(FLASH_ReadByte(UNIQUE_ID_ADDR_BASE + i), 16, 2);
    uart_putc(' ');
  }
  uart_print_str("\r\n");
  uart_print_str("=========================\r\n");
}

// void diag_log_sample(adc_raw_t raw, adc_filtered_t filtered, uint16_t pwm_val,
//                      uint16_t pwm_max, uint16_t analog_val) {
//   uart_print_str("[");
//   uart_print_uint((uint16_t)(systick_now() & 0xFFFF), 10, 0);
//   uart_print_str("ms] ADC: raw→filtered=");
//   uart_print_uint(raw, 10, 0);
//   uart_print_str("→");
//   uart_print_uint(filtered, 10, 0);
//   uart_print_str("/");
//   uart_print_uint(ADC_MAX_VALUE, 10, 0);
//   uart_print_str(" (");
//   uart_print_percent(filtered, ADC_MAX_VALUE);
//   uart_print_str("%) ");

//   uart_print_str("PWM: ");
//   uart_print_uint(pwm_val, 10, 0);
//   uart_print_str("/");
//   uart_print_uint(pwm_max, 10, 0);
//   uart_print_str(" (");
//   uart_print_percent(pwm_val, pwm_max);
//   uart_print_str("%) ");

//   uart_print_str("Analog: ");
//   uart_print_uint(analog_val, 10, 0);

//   uart_putc(' ');

//   uart_print_str("FAULT=");
//   uart_print_str(diag_led_driver_fault_active() ? "DETECTED" : "NONE");
//   uart_print_str(" STATUS=");
//   uart_print_str(diag_led_driver_status_abnormal() ? "ABNORMAL" : "OK");
//   uart_print_str("\r\n");
// }

#endif /* ENABLE_UART_LOGS */
