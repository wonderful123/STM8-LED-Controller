#include "adc_filter.h"

#include "config.h"

#if ADC_FILTER_SMOOTHING == 0
#error "ADC_FILTER_SMOOTHING must be > 0"
#endif

#define ADC_FILTER_MAX_JUMP ((ADC_MAX_VALUE * ADC_FILTER_MAX_JUMP_PCT) / 100)
#define ABS_DIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

static inline adc_filtered_t filter_output(const adc_filter_t* f) {
  return (adc_filtered_t)((f->accumulator + (ADC_FILTER_SMOOTHING >> 1)) /
                          ADC_FILTER_SMOOTHING);
}

adc_filtered_t adc_filter_sample(adc_filter_t* f, adc_raw_t raw) {
  // --- ±LSB jitter suppression
  if (ABS_DIFF(raw, f->last_raw) <= ADC_JITTER_DEADZONE_LSB) {
    raw = f->last_raw;
  }

  // --- first sample initialization
  if (!f->initialized) {
    f->accumulator = (uint32_t)raw * ADC_FILTER_SMOOTHING;
    f->initialized = 1;
    f->last_raw = raw;
    return raw;
  }

  adc_filtered_t prev = filter_output(f);

  // --- bounded-step limiter
  int16_t diff = (int16_t)raw - (int16_t)prev;
  if (diff > (int16_t)ADC_FILTER_MAX_JUMP) {
    raw = prev + ADC_FILTER_MAX_JUMP;
  } else if (diff < -(int16_t)ADC_FILTER_MAX_JUMP) {
    raw = prev - ADC_FILTER_MAX_JUMP;
  }

  // update jitter tracking
  f->last_raw = raw;

  // --- EMA update
  f->accumulator += raw - (f->accumulator / ADC_FILTER_SMOOTHING);
  return filter_output(f);
}

void adc_filter_reset(adc_filter_t* f) {
  f->accumulator = 0;
  f->last_raw = 0;
  f->initialized = 0;
}
