#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stm8s.h>

// ==============================
// System Clock
// ==============================

#define SYS_CLK_HZ 16000000UL  // 16 MHz HSI

// ==============================
// Hybrid Dimming Configuration
// ==============================

// --- User-adjustable control values ---
#define ANALOG_THRESHOLD_PERCENT \
  5  // Threshold for analog control before pwm dimming takes over
#define BRIGHTNESS_RAMP_TIME_MS 1000  // Time between brightness changes in ms

// ==============================
// IADJ PWM (TIM1_CH1 on PC6)
// ==============================

#define IADJ_PWM_FREQ_HZ 60000UL
#define IADJ_TIM1_PRESCALER 0
#define IADJ_PWM_PERIOD_TICKS ((SYS_CLK_HZ / IADJ_PWM_FREQ_HZ) - 1)

#define IADJ_MAX_CURRENT_MA 540

#define IADJ_CTRL_MIN_VOLTAGE_MV 125
#define IADJ_CTRL_MAX_VOLTAGE_MV 1250

#define IADJ_DIVIDER_MAX_VOLTAGE \
  (3.3f * 2700.0f /              \
   (3300.0f + 2700.0f))  // Using 3.3V and resistor divider values
#define IADJ_DUTY_FOR_MAX_CURRENT (1.25f / IADJ_DIVIDER_MAX_VOLTAGE)
#define IADJ_TICKS_FOR_MAX_BRIGHTNESS \
  (uint16_t)(IADJ_PWM_PERIOD_TICKS * IADJ_DUTY_FOR_MAX_CURRENT)

// ==============================
// LED PWM (TIM2_CH1 on PC5)
// ==============================

#define LED_PWM_FREQUENCY_HZ 1000
#define LED_PWM_PERIOD_TICKS ((SYS_CLK_HZ / LED_PWM_FREQUENCY_HZ) - 1)

// ==============================
// Typedefs
// ==============================

typedef uint16_t timer_ticks_t;

// ==============================
// UART Configuration
// ==============================

#define UART_BAUD 115200UL // 115200 baud
// #define ENABLE_UART_LOGS 1

// ==============================
// ADC Configuration
// ==============================

#define ADC_MAX_VALUE 1023U  // 10-bit ADC range
#define ADC_FILTER_SMOOTHING 8
#define ADC_FILTER_MAX_JUMP_PCT 12
#define ADC_JITTER_DEADZONE_LSB 2

// ==============================
// Timer Configuration
// ==============================

#define FAST_SAMPLE_INTERVAL_MS \
  5  // Fast sample interval for ADC and control loop
#define LOG_INTERVAL_MS 500
#define TIMER4_PRESCALER TIM4_PRESCALER_128
#define TIMER4_PERIOD_FOR_1MS 124
#define TIM4_UPDATE_OVERFLOW_IRQ_VECTOR_NUMBER 23

// ==============================
// Diagnostics / Status Inputs
// ==============================

#define FAULT_GPIO_PORT GPIOA
#define FAULT_GPIO_PIN GPIO_PIN_3
#define STATUS_GPIO_PORT GPIOB
#define STATUS_GPIO_PIN GPIO_PIN_5

// ==============================
// Power Management
// ==============================

#define MAX_PM_CALLBACKS 8

#endif  // CONFIG_H