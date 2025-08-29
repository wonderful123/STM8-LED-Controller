#ifndef UART_H
#define UART_H

#include <stdbool.h>  // For bool, true, false
#include <stdint.h>   // For uint8_t, uint16_t

#include "config.h"

// Forward declaration for config macros - this is not ideal, config.h should be
// included by files needing it. However, to make the uart_tx_isr_handler
// declaration conditional based on ENABLE_UART_RINGBUF_TX, we need to know
// about it. A better solution is for stm8s_it.c to include config.h. For now,
// we assume these macros will be defined globally or via config.h included by
// the .c files.

/**
 * @brief Initializes the UART1 peripheral.
 * Configures GPIO pins for TX and RX, sets up UART parameters (baud rate, word
 * length, etc.), and enables the UART. If ring buffer transmission is enabled,
 * the TXE interrupt is initially disabled. Global interrupts should be enabled
 * after calling this function for ISR to work.
 */
void uart_init(void);

/**
 * @brief Sends a single character via UART.
 * If ENABLE_UART_RINGBUF_TX is true, the character is added to a transmit ring
 * buffer, and transmission is handled by an ISR. The TXE interrupt is enabled
 * if not already active. If ENABLE_UART_RINGBUF_TX is false, this function
 * blocks until the character is sent.
 *
 * @param c The character to send.
 * @return true if the character was successfully queued (ring buffer) or sent
 * (blocking), false if the ring buffer was full.
 */
bool uart_putc(uint8_t c);

/**
 * @brief Sends a null-terminated string via UART.
 *
 * @param s Pointer to the null-terminated string.
 * @return true if the entire string was successfully queued/sent,
 * false if any character failed (e.g., buffer full).
 */
bool uart_print_string(const char* s);

/**
 * @brief Sends an unsigned 16-bit integer as a decimal string via UART.
 *
 * @param val The uint16_t value to send.
 * @return true if the entire number was successfully queued/sent,
 * false if any character failed.
 */
bool uart_print_uint16(uint16_t val);

/**
 * @brief Sends an unsigned 8-bit integer as a 2-character hexadecimal string
 * via UART.
 *
 * @param val The uint8_t value to send.
 * @return true if the entire hex string was successfully queued/sent,
 * false if any character failed.
 */
bool uart_print_hex8(uint8_t val);

/**
 * @brief Sends an unsigned 16-bit integer as a 4-character hexadecimal string
 * via UART.
 *
 * @param val The uint16_t value to send.
 * @return true if the entire hex string was successfully queued/sent,
 * false if any character failed.
 */
bool uart_print_hex16(uint16_t val);

/**
 * @brief Standard putchar function implementation for redirecting stdout (e.g.,
 * printf). This function attempts to send a character via UART.
 *
 * @param c The character to send (as an int).
 * @return The character written (as an int) if successful, or -1 on error.
 */
int putchar(int c);

// Conditionally declare the ISR handler function if ring buffer TX is enabled.
// This function needs to be called from the actual ISR in stm8s_it.c or
// equivalent. Ensure config.h (which defines ENABLE_UART_RINGBUF_TX) is
// included before uart.h in stm8s_it.c, or that ENABLE_UART_RINGBUF_TX is
// globally defined.
#if defined(ENABLE_UART_LOGS) && defined(ENABLE_UART_RINGBUF_TX)
/**
 * @brief Handles the UART Transmit Data Register Empty (TXE) interrupt logic.
 * This function should be called by the actual ISR (UART1_TX_IRQHandler)
 * defined in the project's interrupt vector file (e.g., stm8s_it.c).
 */
void uart_tx_isr_handler(void);
#endif

#endif  // UART_H
