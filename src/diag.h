#ifndef DIAG_H
#define DIAG_H

#include <stdint.h>

#include "adc_filter.h"
#include "config.h"

#if ENABLE_UART_LOGS

void diag_capture_reset_flags(void);
uint8_t diag_get_reset_flags(void);
void diag_boot_log(void);

/**
 * Log a runtime sample.
 * @param raw          ADC raw value
 * @param filtered     Filtered ADC value
 * @param pwm_val      Current PWM compare value
 * @param pwm_max      PWM period (ARR/resolution)
 * @param analog_val   Current analog compare value (IADJ)
 */
// void diag_log_sample(adc_raw_t raw, adc_filtered_t filtered, uint16_t pwm_val,
//                      uint16_t pwm_max, uint16_t analog_val);

#endif /* ENABLE_UART_LOGS */
#endif /* DIAG_H */
