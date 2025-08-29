#include "adc_filter.h"

#include "config.h"

#if ADC_FILTER_SMOOTHING == 0
#error "ADC_FILTER_SMOOTHING must be > 0"
#endif

#define MAX_JUMP ((ADC_MAX_VALUE * ADC_FILTER_MAX_JUMP_PCT) / 100)
#define ABS_DIFF(a, b) ((a) > (b) ? (a) - (b) : (b) - (a))

static inline adc_filtered_t filter_output(const adc_filter_t* f) {
  return (adc_filtered_t)((f->accumulator + (ADC_FILTER_SMOOTHING >> 1)) /
                          ADC_FILTER_SMOOTHING);
}

adc_filtered_t adc_filter_sample(adc_filter_t* f, adc_raw_t raw) {
#if ADC_FILTER_SMOOTHING == 1
  f->last_raw = raw;
  f->accumulator = raw;
  f->initialized = 1;
  return raw;
#endif

  if (ABS_DIFF(raw, f->last_raw) <= ADC_JITTER_DEADZONE_LSB) {
    raw = f->last_raw;
  }

  if (!f->initialized) {
    f->accumulator = (uint32_t)raw * ADC_FILTER_SMOOTHING;
    f->initialized = 1;
    f->last_raw = raw;
    return raw;
  }

  adc_filtered_t prev = filter_output(f);
  int16_t diff = (int16_t)raw - (int16_t)prev;

  if (diff > (int16_t)MAX_JUMP) {
    raw = prev + MAX_JUMP;
  } else if (diff < -(int16_t)MAX_JUMP) {
    raw = prev - MAX_JUMP;
  }
  f->last_raw = raw;

  uint32_t acc = f->accumulator;
  f->accumulator = acc + raw - acc / ADC_FILTER_SMOOTHING;
  return filter_output(f);
}

void adc_filter_reset(adc_filter_t* f) {
  f->accumulator = 0;
  f->last_raw = 0;
  f->initialized = 0;
}
