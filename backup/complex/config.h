#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stm8s.h>

// ==============================
// Typedefs
// ==============================

typedef uint16_t timer_ticks_t;

// ==============================
// System Clock
// ==============================

#define SYS_CLK_HZ 16000000UL  // 16 MHz HSI

// ==============================
// UART Configuration
// ==============================

#define UART_BAUD 115200UL  // 115200 baud
// #define ENABLE_UART_LOGS 1
#define ENABLE_UART_RINGBUF_TX 1  // 0 = blocking mode
#define UART_TX_BUF_SIZE 512      // Size of the transmit ring buffer.

// ==============================
// ADC Configuration
// ==============================

#define ADC_MAX_VALUE 1023U  // 10-bit ADC range

// ==============================
// Timer Configuration
// ==============================

#define LOG_INTERVAL_MS 500  // UART diagnostics interval
#define TIMER4_PRESCALER TIM4_PRESCALER_128
#define TIMER4_PERIOD_FOR_1MS 124  // 1ms tick at 16MHz / 128
#define TIM4_UPDATE_OVERFLOW_IRQ_VECTOR_NUMBER 23

// ==============================
// IADJ PWM (TIM1_CH1 on PC6)
// ==============================

#define IADJ_PWM_FREQ_HZ 30000UL
#define IADJ_TIM1_PRESCALER 0
#define IADJ_TARGET_CURRENT_MA 540
#define IADJ_MAX_CURRENT_MA 540
#define IADJ_CTRL_MIN_VOLTAGE_MV 125
#define IADJ_CTRL_MAX_VOLTAGE_MV 1250

#define IADJ_MIN_CURRENT_MA \
  ((IADJ_MAX_CURRENT_MA * IADJ_CTRL_MIN_VOLTAGE_MV) / IADJ_CTRL_MAX_VOLTAGE_MV)

#ifndef IADJ_SAFE_MIN_CURRENT_MA
#define IADJ_SAFE_MIN_CURRENT_MA 50
#endif

#ifndef IADJ_SAFE_MAX_CURRENT_MA
#define IADJ_SAFE_MAX_CURRENT_MA IADJ_MAX_CURRENT_MA
#endif

// ==============================
// LED PWM (TIM2_CH1 on PC5)
// ==============================

#define LED_PWM_FREQUENCY_HZ 1200

// ==============================
// ADC Filtering Configuration
// ==============================

/**
 * ADC filter smoothing factor.
 * Acts as the EMA divisor; must be > 0 and power-of-two.
 * Larger = slower response.
 */
#define ADC_FILTER_SMOOTHING 8  // α = 1/8

/**
 * Max allowed jump between filtered samples, in % of full scale.
 * Prevents large spikes from pot glitches.
 */
#define ADC_FILTER_MAX_JUMP_PCT 12

/**
 * Raw ADC noise suppression threshold in LSBs.
 */
#define ADC_JITTER_DEADZONE_LSB 2

// ==============================
// PWM Dimming Smooth Control
// ==============================

#define FAST_SAMPLE_INTERVAL_MS 10
#define PWM_RAMP_TIME_MS 3500  // desired full-scale ramp time
#define PWM_RAMP_MIN_VISIBLE_PERMILLE 10
#define LED_PWM_PERIOD ((SYS_CLK_HZ / LED_PWM_FREQUENCY_HZ) - 1)
#define PWM_RAMP_STEPS (PWM_RAMP_TIME_MS / FAST_SAMPLE_INTERVAL_MS)
#define PWM_RAMP_STEP_TICKS \
  ((LED_PWM_PERIOD + PWM_RAMP_STEPS / 2) / PWM_RAMP_STEPS)

// ==============================
// Gamma Correction
// ==============================

#define GAMMA_INTERPOLATION_SCALE (ADC_MAX_VALUE / (GAMMA_TABLE_SIZE - 1))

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
