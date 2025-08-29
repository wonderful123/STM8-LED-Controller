#include "adc_filter.h"

adc_filtered_t adc_filter_sample(adc_filter_t* f, adc_raw_t raw) {
  (void)f;     // unused
  return raw;  // Pass-through for now
}

void adc_filter_reset(adc_filter_t* f) {
  (void)f;  // No state, so nothing to do
}
