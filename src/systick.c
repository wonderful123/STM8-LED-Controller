// systick.c
#include "systick.h"

#include <stm8s.h>

#include "config.h"

static volatile uint32_t ms = 0;
static volatile bool fast_flag = false;
static volatile bool log_flag = false;

void systick_init(void) {
  TIM4_DeInit();
  TIM4_TimeBaseInit(TIMER4_PRESCALER, TIMER4_PERIOD_FOR_1MS);
  TIM4_ITConfig(TIM4_IT_UPDATE, ENABLE);
  TIM4_Cmd(ENABLE);
  enableInterrupts();
}

void TIM4_UPD_OVF_IRQHandler(void)
    __interrupt(TIM4_UPDATE_OVERFLOW_IRQ_VECTOR_NUMBER) {
  TIM4_ClearITPendingBit(TIM4_IT_UPDATE);
  ms++;
  static uint16_t cnt20 = 0, cnt500 = 0;
  if (++cnt20 >= FAST_SAMPLE_INTERVAL_MS) {
    cnt20 = 0;
    fast_flag = true;
  }
  if (++cnt500 >= LOG_INTERVAL_MS) {
    cnt500 = 0;
    log_flag = true;
  }
}

bool systick_fast_due(void) {
  if (!fast_flag) return false;
  fast_flag = false;
  return true;
}

bool systick_log_due(void) {
  if (!log_flag) return false;
  log_flag = false;
  return true;
}

// NOTE: wraps every ~49.7 days at 1ms tick
uint32_t systick_now(void) {
  uint32_t current_ms;
  disableInterrupts();  // Macro usually mapping to __asm__("sim")
  current_ms = ms;
  enableInterrupts();  // Macro usually mapping to __asm__("rim")
  return current_ms;
}