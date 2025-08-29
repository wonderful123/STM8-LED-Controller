#ifndef ADC_FILTER_H
#define ADC_FILTER_H

#include <stdint.h>

typedef uint16_t adc_raw_t;
typedef uint16_t adc_filtered_t;

typedef struct {
  uint32_t accumulator;
  uint8_t initialized;
  adc_raw_t last_raw;
} adc_filter_t;

/**
 * Apply EMA filtering with jitter suppression and spike limiting.
 * Returns a filtered ADC value.
 */
adc_filtered_t adc_filter_sample(adc_filter_t* f, adc_raw_t raw);

/**
 * Reset the internal filter state.
 */
void adc_filter_reset(adc_filter_t* f);

#endif  // ADC_FILTER_H
