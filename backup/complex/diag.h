#ifndef DIAG_H
#define DIAG_H

#include <stdint.h>

#include "config.h"

#if ENABLE_UART_LOGS

void diag_capture_reset_flags(void);
uint8_t diag_get_reset_flags(void);

void diag_boot_log(void);

void diag_log_sample(uint16_t adc_raw, uint16_t adc_filtered,
                     uint32_t pwm_duty_ticks, uint16_t pwm_period_ticks);

#endif  // ENABLE_UART_LOGS

#endif  // DIAG_H
