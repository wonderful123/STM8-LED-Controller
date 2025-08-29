#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"

#if ENABLE_UART_LOGS

void uart_init(void);
bool uart_putc(uint8_t c);
bool uart_print_str(const char *s);
bool uart_print_uint(uint32_t v, uint8_t base, uint8_t min_width);
void uart_print_percent(uint16_t value, uint16_t max);

#endif /* ENABLE_UART_LOGS */
#endif /* UART_H */
