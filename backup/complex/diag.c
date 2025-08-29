#include "diag.h"

#if ENABLE_UART_LOGS

#include <stddef.h>
#include <stm8s.h>

#include "config.h"
#include "diag_led_driver.h"
#include "systick.h"
#include "uart.h"

// ==============================
// Constants
// ==============================

#define RST_FLAG_PINF 0x40
#define RST_FLAG_PORF 0x20
#define RST_FLAG_EMCF 0x10
#define RST_FLAG_ILLOPF 0x08
#define RST_FLAG_IWDGF 0x04
#define RST_FLAG_WWDGF 0x02
#define RST_FLAG_SWIMF 0x01

static const uint16_t UNIQUE_ID_ADDR_BASE = 0x4860;
static const uint8_t UNIQUE_ID_LENGTH = 12;

static const uint16_t CPU_ID_ADDR_HIGH = 0x486E;
static const uint16_t CPU_ID_ADDR_LOW = 0x486F;

#define ARRAY_LEN(x) (sizeof(x) / sizeof((x)[0]))

// ==============================
// Reset Flag Storage
// ==============================

static uint8_t s_reset_flags = 0;

void diag_capture_reset_flags(void) {
  s_reset_flags = RST->SR;
  RST->SR = 0x00;  // Clear flags
}

uint8_t diag_get_reset_flags(void) { return s_reset_flags; }

// ==============================
// CPU ID Table
// ==============================

typedef struct {
  uint16_t id;
  const char* name;
} cpu_id_entry_t;

static const cpu_id_entry_t cpu_ids[] = {
    {0x1003, "STM8S003F3"}, {0x1013, "STM8S103F3"}, {0x0000, NULL}  // Sentinel
};

// ==============================
// UART Print Helpers
// ==============================

static void uart_print_label(const char* label) {
  uart_print_string(label);
  uart_print_string(" : ");
}

static void uart_print_percent(uint16_t value, uint16_t max) {
  uint8_t percent = ((uint32_t)value * 100) / max;
  uart_print_uint16(percent);
  uart_print_string("%");
}

static void uart_print_ratio_with_percent(uint16_t value, uint16_t max) {
  uart_print_uint16(value);
  uart_print_string("/");
  uart_print_uint16(max);
  uart_print_string(" (");
  uart_print_percent(value, max);
  uart_print_string(")");
}

static void uart_print_labeled_percent(const char* label, uint16_t value,
                                       uint16_t max) {
  uart_print_string(label);
  uart_print_string("=");
  uart_print_ratio_with_percent(value, max);
}

static void diag_print_led_driver_status(void) {
  uart_print_string(" | LED_DRV: FAULT=");
  uart_print_string(diag_led_driver_fault_active() ? "DETECTED" : "NONE");
  uart_print_string(" STATUS=");
  uart_print_string(diag_led_driver_status_abnormal() ? "ABNORMAL" : "OK");
}

// ==============================
// Diagnostics Internals
// ==============================

static uint16_t diag_read_cpu_id(void) {
  return ((uint16_t)FLASH_ReadByte(CPU_ID_ADDR_HIGH) << 8) |
         FLASH_ReadByte(CPU_ID_ADDR_LOW);
}

static void diag_log_reset_cause(uint8_t flags) {
  static const struct {
    uint8_t flag;
    const char* name;
  } reset_causes[] = {
      {RST_FLAG_PORF, "PORF"},   {RST_FLAG_PINF, "PINF"},
      {RST_FLAG_EMCF, "EMCF"},   {RST_FLAG_ILLOPF, "ILLOPF"},
      {RST_FLAG_IWDGF, "IWDGF"}, {RST_FLAG_WWDGF, "WWDGF"},
      {RST_FLAG_SWIMF, "SWIMF"},
  };

  if (flags == 0) {
    uart_print_string("No Flags Set");
    return;
  }

  for (uint8_t i = 0; i < ARRAY_LEN(reset_causes); ++i) {
    if (flags & reset_causes[i].flag) {
      uart_print_string(reset_causes[i].name);
      uart_print_string(" ");
    }
  }
}

static void diag_log_unique_id(void) {
  uart_print_label("UNIQUE_ID");
  for (uint8_t i = 0; i < UNIQUE_ID_LENGTH; ++i) {
    uart_print_hex8(FLASH_ReadByte(UNIQUE_ID_ADDR_BASE + i));
    uart_print_string(" ");
  }
  uart_print_string("\r\n");
}

// ==============================
// Public Interface
// ==============================

void diag_boot_log(void) {
  uart_print_string("=== STM8 SYSTEM INITIALIZED ===\r\n");

  // CPU ID
  uint16_t id = diag_read_cpu_id();
  uart_print_label("CPU ID");
  uart_print_string("0x");
  uart_print_hex16(id);
  uart_print_string(" (");

  const char* name = "Unknown MCU";
  for (uint8_t i = 0; cpu_ids[i].name; i++) {
    if (cpu_ids[i].id == id) {
      name = cpu_ids[i].name;
      break;
    }
  }
  uart_print_string(name);
  uart_print_string(")\r\n");

  // Unique ID
  diag_log_unique_id();

  // System clock
  uart_print_label("SYS CLOCK");
  uart_print_uint16(SYS_CLK_HZ / 1000000);
  uart_print_string(" MHz internal RC oscillator\r\n");

  // UART config
  uart_print_label("UART1");
  uart_print_uint16(UART_BAUD);
  uart_print_string(" baud, 8N1 config (TX: PD5, RX: PD6)\r\n");

  // Timer config
  uart_print_label("TIMER4");
  uart_print_string("1 ms interrupt interval (prescaler 128, reload ");
  uart_print_uint16(TIMER4_PERIOD_FOR_1MS);
  uart_print_string(")\r\n");

  // ADC config
  uart_print_label("ADC");
  uart_print_string("10-bit resolution (0-");
  uart_print_uint16(ADC_MAX_VALUE);
  uart_print_string("), sampling CH3 (PD2) every ");
  uart_print_uint16(FAST_SAMPLE_INTERVAL_MS);
  uart_print_string(" ms\r\n");

  // IADJ PWM config
  timer_ticks_t iadj_period = (SYS_CLK_HZ / IADJ_PWM_FREQ_HZ) - 1;
  const uint16_t full_scale_duty = ((uint32_t)(iadj_period + 1) * 841U) / 1000U;
  timer_ticks_t iadj_duty =
      ((uint32_t)IADJ_TARGET_CURRENT_MA * full_scale_duty) /
      IADJ_MAX_CURRENT_MA;

  uart_print_label("PWM1 (IADJ)");
  uart_print_uint16(IADJ_PWM_FREQ_HZ / 1000);
  uart_print_string(" kHz signal on PC6, ");
  uart_print_ratio_with_percent(iadj_duty, iadj_period + 1);
  uart_print_string(" duty, mapped to ");
  uart_print_uint16(IADJ_TARGET_CURRENT_MA);
  uart_print_string(" mA current\r\n");

  // LED PWM config
  uart_print_label("PWM2 (LED)");
  if (LED_PWM_FREQUENCY_HZ % 1000 == 0) {
    uart_print_uint16(LED_PWM_FREQUENCY_HZ / 1000);
    uart_print_string(" kHz");
  } else {
    uart_print_uint16(LED_PWM_FREQUENCY_HZ);
    uart_print_string(" Hz");
  }
  uart_print_string(" signal on PC5, 0% duty (off)\r\n");

  // Reset cause
  uart_print_label("RESET_CAUSE");
  diag_log_reset_cause(diag_get_reset_flags());
  uart_print_string("(0x");
  uart_print_hex8(diag_get_reset_flags());
  uart_print_string(")\r\n");

  diag_print_led_driver_status();

  uart_print_string("===============================\r\n\r\n");
}

void diag_log_sample(uint16_t adc_raw, uint16_t adc_filtered,
                     uint32_t pwm_duty_ticks, uint16_t pwm_period_ticks_val) {
  uint16_t timestamp = (uint16_t)(systick_now() & 0xFFFF);
  uint16_t period = pwm_period_ticks_val + 1;

  uart_print_string("[");
  uart_print_uint16(timestamp);
  uart_print_string("ms] ");

  uart_print_string("ADC: raw→filtered=");
  uart_print_uint16(adc_raw);
  uart_print_string("→");
  uart_print_uint16(adc_filtered);
  uart_print_string("/");
  uart_print_uint16(ADC_MAX_VALUE);
  uart_print_string(" (");
  uart_print_percent(adc_filtered, ADC_MAX_VALUE);
  uart_print_string("%)");

  uart_print_string(" | PWM: ");
  uart_print_ratio_with_percent(pwm_duty_ticks, period);

  uart_print_string(" | Est.Brightness: ");
  uart_print_percent(adc_filtered, ADC_MAX_VALUE);

  diag_print_led_driver_status();
  uart_print_string("\r\n");
}

#endif  // ENABLE_UART_LOGS
