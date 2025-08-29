#include "diag_led_driver.h"

#include "config.h"
#include "stm8s_gpio.h"

void diag_led_driver_init(void) {
  // FAULT: external pull-up, input floating
  GPIO_Init(FAULT_GPIO_PORT, FAULT_GPIO_PIN, GPIO_MODE_IN_FL_NO_IT);
  // STATUS: assume open-drain, enable internal pull-up
  GPIO_Init(STATUS_GPIO_PORT, STATUS_GPIO_PIN, GPIO_MODE_IN_PU_NO_IT);
}

bool diag_led_driver_fault_active(void) {
  // AL8871Q: FAULT is active low
  return (GPIO_ReadInputPin(FAULT_GPIO_PORT, FAULT_GPIO_PIN) == RESET);
}

bool diag_led_driver_status_abnormal(void) {
  // AL8871Q: STATUS is active low (abnormal)
  return (GPIO_ReadInputPin(STATUS_GPIO_PORT, STATUS_GPIO_PIN) == RESET);
}
