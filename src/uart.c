// src/uart.c
#include "uart.h"

#include "config.h"
#include "stm8s.h"
#include "stm8s_gpio.h"
#include "stm8s_uart1.h"

#if ENABLE_UART_LOGS

#define UART_PORT GPIOD
#define UART_PIN GPIO_PIN_5

void uart_init(void) {
  GPIO_Init(UART_PORT, UART_PIN, GPIO_MODE_OUT_PP_HIGH_FAST);
  UART1_DeInit();
  UART1_Init(UART_BAUD, UART1_WORDLENGTH_8D, UART1_STOPBITS_1, UART1_PARITY_NO,
             UART1_SYNCMODE_CLOCK_DISABLE, UART1_MODE_TXRX_ENABLE);
  UART1_Cmd(ENABLE);
}

bool uart_putc(uint8_t c) {
  while (
      !UART1_GetFlagStatus(UART1_FLAG_TXE));  // Wait until TX buffer is empty
  UART1_SendData8(c);
  return true;  // Assuming success as it blocks until sent
}

bool uart_print_str(const char *s) {
  while (*s) {
    if (!uart_putc((uint8_t)*s++)) return false;
  }
  return true;
}

static const char HEX_DIGITS[] = "0123456789ABCDEF";

bool uart_print_uint(uint32_t v, uint8_t base, uint8_t min_width) {
  char tmp[11];  // Max 10 digits for 32-bit decimal + null, or 8 for hex + null
  uint8_t i = 0;
  if (v == 0 &&
      min_width == 0) {  // Handle printing 0 explicitly if min_width is 0
    if (!uart_putc('0')) return false;
    return true;
  }
  do {
    tmp[i++] = (base == 16) ? HEX_DIGITS[v & 0xF] : ('0' + (v % 10));
    v = (base == 16) ? (v >> 4) : (v / 10);
  } while (v);

  while (i < min_width) {
    tmp[i++] = '0';  // Pad with leading zeros
  }

  while (i > 0) {
    if (!uart_putc(tmp[--i])) return false;
  }
  return true;
}

void uart_print_percent(uint16_t value, uint16_t max) {
  if (max == 0) {            // Avoid division by zero
    uart_print_str("N/A%");  // Or some other error indication
    return;
  }
  uint32_t pct = ((uint32_t)value * 100U) / max;
  uart_print_uint(pct, 10, 0);
  uart_putc('%');
}

/**
 * @brief Retargets a character for printf-like functions to the UART.
 *
 * This function is called by the C standard library's printf family
 * (e.g., vprintf, printf) to output a single character. The name '_putchar'
 * is a common convention for this purpose, matching the undefined global
 * symbol from the linker warning.
 *
 * @param c The character to be transmitted (passed as an int).
 * @return The character written (as an int). This implementation assumes
 * success as uart_putc blocks until the character is sent.
 */
int putchar(int c) {
  // Call your existing UART character transmit function
  uart_putc((uint8_t)c);
  // Standard C's putchar returns the character written on success
  return c;
}

#endif /* ENABLE_UART_LOGS */