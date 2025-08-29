#include "uart.h"

#include "config.h"  // Assumed to provide ENABLE_UART_LOGS, ENABLE_UART_RINGBUF_TX, UART_BAUD,
// and potentially macros for disableInterrupts()/enableInterrupts()

#include "stm8s_gpio.h"   // STM8S GPIO peripheral library
#include "stm8s_uart1.h"  // STM8S UART1 peripheral library

// Only compile the UART functionality if ENABLE_UART_LOGS is defined and
// non-zero.
#if ENABLE_UART_LOGS

// ==============================
// UART Pin Configuration
// ==============================
// Define the GPIO port and pin for UART TX.
static GPIO_TypeDef* const UART_TX_PORT = GPIOD;
static const uint8_t UART_TX_PIN = GPIO_PIN_5;
// Define the GPIO port and pin for UART RX.
static GPIO_TypeDef* const UART_RX_PORT = GPIOD;
static const uint8_t UART_RX_PIN = GPIO_PIN_6;

// Conditional compilation for UART transmit ring buffer.
#if ENABLE_UART_RINGBUF_TX
static volatile uint8_t tx_buf[UART_TX_BUF_SIZE];  // Transmit ring buffer.
static volatile uint16_t tx_head =
    0;  // Head index of the ring buffer (where new data is written).
static volatile uint16_t tx_tail = 0;  // Tail index of the ring buffer (where
                                       // data is read for transmission).
static volatile bool tx_busy =
    false;  // Flag to indicate if the UART transmitter is currently busy
            // (ISR is active).
#endif      // ENABLE_UART_RINGBUF_TX

// ==============================
// UART Initialization
// ==============================
void uart_init(void) {
  // Initialize TX pin (PD5) as output push-pull, high speed.
  GPIO_Init(UART_TX_PORT, UART_TX_PIN, GPIO_MODE_OUT_PP_HIGH_FAST);
  // Initialize RX pin (PD6) as input floating, no interrupt.
  GPIO_Init(UART_RX_PORT, UART_RX_PIN, GPIO_MODE_IN_FL_NO_IT);

  // De-initialize UART1 to reset its configuration.
  UART1_DeInit();
  // Initialize UART1 with specified parameters.
  // UART_BAUD should be defined in config.h (e.g., 115200).
  UART1_Init(UART_BAUD, UART1_WORDLENGTH_8D, UART1_STOPBITS_1, UART1_PARITY_NO,
             UART1_SYNCMODE_CLOCK_DISABLE, UART1_MODE_TXRX_ENABLE);

#if ENABLE_UART_RINGBUF_TX
  // If ring buffer is used for TX, initially disable the TX Empty (TXE)
  // interrupt. It will be enabled when there's data to send.
  UART1_ITConfig(UART1_IT_TXE, DISABLE);
#endif  // ENABLE_UART_RINGBUF_TX

  // Enable UART1 peripheral.
  UART1_Cmd(ENABLE);
  // Global interrupts must be enabled elsewhere for ISR to work (e.g. after
  // all peripheral inits) The enableInterrupts() call was here, but it's
  // better practice to call it once globally. If you rely on it being here,
  // uncomment the line below. enableInterrupts();
}

// ==============================
// UART TX Output Character
// ==============================
bool uart_putc(uint8_t c) {
#if ENABLE_UART_RINGBUF_TX
  uint16_t next_head;

  // Critical section: disable interrupts while modifying shared buffer
  // variables and checking tx_busy. This prevents race conditions.
  disableInterrupts();  // Macro to disable global interrupts (e.g., sim())

  next_head = (tx_head + 1) % UART_TX_BUF_SIZE;

  if (next_head == tx_tail) {
    enableInterrupts();  // Re-enable interrupts before returning
    return false;        // Buffer is full
  }

  tx_buf[tx_head] = c;
  tx_head = next_head;

  // If the transmitter is not already busy sending data from the buffer,
  // mark it as busy and enable the TXE interrupt to start transmission.
  if (!tx_busy) {
    tx_busy = true;
    UART1_ITConfig(UART1_IT_TXE, ENABLE);  // Enable TXE interrupt
  }
  enableInterrupts();  // Re-enable interrupts
  return true;         // Character successfully added to buffer.
#else
  // Blocking transmission (no ring buffer).
  // Check for Overrun error flag and clear it if set (though OR is mainly for
  // RX).
  if (UART1_GetFlagStatus(UART1_FLAG_OR) == SET) {
    UART1_ClearFlag(UART1_FLAG_OR);
  }
  // Wait until the Transmit Data Register is empty (TXE flag is set).
  while (UART1_GetFlagStatus(UART1_FLAG_TXE) == RESET);
  // Send the character.
  UART1_SendData8(c);
  return true;  // Character successfully sent.
#endif  // ENABLE_UART_RINGBUF_TX
}

// ==============================
// UART TX Output String
// ==============================
bool uart_print_string(const char* s) {
  // Iterate through the string until null terminator.
  while (*s) {
    // Send each character. If uart_putc fails (e.g., buffer full), return
    // false.
    if (!uart_putc((uint8_t)*s++)) {
      return false;
    }
  }
  return true;  // Entire string successfully sent/queued.
}

// ==============================
// UART TX Output Unsigned 16-bit Integer
// ==============================
bool uart_print_uint16(uint16_t val) {
  char buf[6];  // Buffer for string representation (max 5 digits for 65535 +
                // null terminator for safety).
  uint8_t i = 0;

  // Handle the case of 0 separately.
  if (val == 0) {
    if (!uart_putc('0')) {
      return false;
    }
    return true;
  }

  // Convert the number to a string in reverse order.
  // Max 5 chars for uint16_t (65535).
  while (val > 0 &&
         i < (sizeof(buf) - 1)) {  // Ensure we don't overflow buf (leave one
                                   // for safety if we were to null terminate)
    buf[i++] = '0' + (val % 10);
    val /= 10;
  }

  // Print the characters in the correct order.
  while (i > 0) {
    if (!uart_putc(buf[--i])) {
      return false;
    }
  }
  return true;  // Number successfully sent/queued.
}

// ==============================
// UART TX Output 8-bit Hex
// ==============================
bool uart_print_hex8(uint8_t val) {
  // Iterate through the two nibbles of the byte (high nibble then low nibble).
  for (int nibble_index = 1; nibble_index >= 0; --nibble_index) {
    uint8_t nibble = (val >> (nibble_index * 4)) & 0x0F;
    char c = (nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10);
    if (!uart_putc((uint8_t)c)) {
      return false;
    }
  }
  return true;  // Hex value successfully sent/queued.
}

// ==============================
// UART TX Output 16-bit Hex
// ==============================
bool uart_print_hex16(uint16_t val) {
  // Iterate through the four nibbles of the 16-bit value.
  for (int nibble_index = 3; nibble_index >= 0; --nibble_index) {
    uint8_t nibble = (val >> (nibble_index * 4)) & 0x0F;
    char c = (nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10);
    if (!uart_putc((uint8_t)c)) {
      return false;
    }
  }
  return true;  // Hex value successfully sent/queued.
}

// ==============================
// Standard putchar Implementation
// ==============================
// This allows using standard library functions like printf if they are
// configured to use putchar for output.
int putchar(int c) {
  // Try to send the character via UART.
  // If successful, return the character; otherwise, return -1 (EOF or error).
  return uart_putc((uint8_t)c) ? c : -1;
}

// ==============================
// TXE Interrupt Service Routine Handler Logic
// ==============================
#if ENABLE_UART_RINGBUF_TX
/**
 * @brief Handles the UART Transmit Data Register Empty (TXE) interrupt logic.
 * This function is called by the actual ISR (UART1_TX_IRQHandler)
 * defined in the project's interrupt vector file (e.g., stm8s_it.c).
 */
void uart_tx_isr_handler(void) {
  // This function is now called from the ISR defined in stm8s_it.c or
  // equivalent. No need for __interrupt keyword or pragma here.

  // Check if there is data in the buffer to send (tail != head).
  if (tx_tail != tx_head) {
    UART1_SendData8(tx_buf[tx_tail]);  // Send the character at the tail.
    tx_tail =
        (tx_tail + 1) % UART_TX_BUF_SIZE;  // Move tail to the next position.
  } else {
    // Buffer is empty, disable the TXE interrupt.
    UART1_ITConfig(UART1_IT_TXE, DISABLE);
    tx_busy = false;  // Mark transmitter as no longer busy.
  }
}
// The actual ISR vector definitions (e.g., UART1_TX_IRQHandler for CSMC/SDCC)
// have been removed from this file to prevent multiple definition errors. They
// should be defined in your project's main interrupt handler file (e.g.,
// stm8s_it.c), and that ISR should call this uart_tx_isr_handler() function.

#endif  // ENABLE_UART_RINGBUF_TX

#endif  // ENABLE_UART_LOGS
