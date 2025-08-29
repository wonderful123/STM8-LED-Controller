#ifndef DIAG_LED_DRIVER_H
#define DIAG_LED_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

/**
 * Configure STM8 pins for FAULT and STATUS input.
 */
void diag_led_driver_init(void);

/**
 * Returns true if AL8871Q FAULT pin is asserted (active-low).
 * True means a fault condition exists.
 */
bool diag_led_driver_fault_active(void);

/**
 * Returns true if AL8871Q STATUS pin is low (abnormal).
 * True means abnormal/error/status limit triggered.
 */
bool diag_led_driver_status_abnormal(void);

#endif  // DIAG_LED_DRIVER_H
