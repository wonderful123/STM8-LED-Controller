#include "adc.h"

#include <stm8s_adc1.h>

#include "config.h"

// Example config for channel 3 on PD2, modify as needed for your hardware:
static const struct {
  GPIO_TypeDef* port;
  uint8_t pin;
  ADC1_Channel_TypeDef channel;
  ADC1_SchmittTrigg_TypeDef schmitt_channel;
  ADC1_PresSel_TypeDef prescaler;
} ADC_CONFIG = {
    .port = GPIOD,
    .pin = GPIO_PIN_2,
    .channel = ADC1_CHANNEL_3,
    .schmitt_channel = ADC1_SCHMITTTRIG_CHANNEL3,
    .prescaler = ADC1_PRESSEL_FCPU_D18,
};

void adc_init(void) {
  GPIO_Init(ADC_CONFIG.port, ADC_CONFIG.pin, GPIO_MODE_IN_FL_NO_IT);

  ADC1_DeInit();
  ADC1_Init(ADC1_CONVERSIONMODE_SINGLE, ADC_CONFIG.channel,
            ADC_CONFIG.prescaler, ADC1_EXTTRIG_GPIO, DISABLE, ADC1_ALIGN_RIGHT,
            ADC_CONFIG.schmitt_channel, DISABLE);
  ADC1_Cmd(ENABLE);
}

adc_raw_t adc_read_raw(void) {
  ADC1_StartConversion();
  while (ADC1_GetFlagStatus(ADC1_FLAG_EOC) == RESET);
  ADC1_ClearFlag(ADC1_FLAG_EOC);
  return ADC1_GetConversionValue();
}
