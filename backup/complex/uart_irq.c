#include "config.h"
#include "uart.h"
#include "stm8s.h"

#if defined(ENABLE_UART_LOGS) && defined(ENABLE_UART_RINGBUF_TX)

void UART1_TX_IRQHandler(void) __interrupt(ITC_IRQ_UART1_TX) {
  uart_tx_isr_handler();
}

#endif
