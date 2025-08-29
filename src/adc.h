#ifndef ADC_H
#define ADC_H

#include <stdint.h>

#include "adc_filter.h"  // For adc_raw_t

/**
 * Initialize ADC on the configured input.
 */
void adc_init(void);

/**
 * Return single raw ADC value.
 */
adc_raw_t adc_read_raw(void);

#endif  // ADC_H
