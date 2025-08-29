#ifndef ADC_H
#define ADC_H

#include <stdint.h>

typedef uint16_t adc_raw_t;

void adc_init(void);
adc_raw_t adc_read_raw(void);

#endif
