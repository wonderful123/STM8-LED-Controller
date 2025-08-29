// src/power_management.c
#include "power_management.h"

#include <stddef.h>
#include <stm8s.h>

#include "config.h"

static PowerState_t s_state = POWER_STATE_ACTIVE;
static uint16_t s_idle_count = 0;

// callback arrays
static power_state_change_callback_t s_pre_cb[MAX_PM_CALLBACKS];
static power_state_change_callback_t s_post_cb[MAX_PM_CALLBACKS];
static uint8_t s_cb_count = 0;

void power_manager_init(void) {
  s_state = POWER_STATE_ACTIVE;
  s_idle_count = 0;
  s_cb_count = 0;
  for (uint8_t i = 0; i < MAX_PM_CALLBACKS; ++i) {
    s_pre_cb[i] = NULL;
    s_post_cb[i] = NULL;
  }
}

bool power_manager_register_callbacks(
    power_state_change_callback_t pre_sleep_cb,
    power_state_change_callback_t post_wakeup_cb) {
  if (s_cb_count >= MAX_PM_CALLBACKS) {
    return false;
  }
  s_pre_cb[s_cb_count] = pre_sleep_cb;
  s_post_cb[s_cb_count] = post_wakeup_cb;
  s_cb_count++;
  return true;
}

void power_manager_notify_activity(void) {
  s_idle_count = 0;
  s_state = POWER_STATE_ACTIVE;
}

void power_manager_run_slice(void) {
  // skip low-power in diagnostic builds
#if ENABLE_UART_LOGS
  return;
#endif

  if (s_idle_count < 0xFFFF) {
    s_idle_count++;
  }

  // fire pre-sleep callbacks
  for (uint8_t i = 0; i < s_cb_count; ++i) {
    if (s_pre_cb[i]) {
      s_pre_cb[i](s_state, POWER_STATE_IDLE);
    }
  }

  s_state = POWER_STATE_IDLE;
  __asm__("wfi");

  // after wake
  for (uint8_t i = 0; i < s_cb_count; ++i) {
    if (s_post_cb[i]) {
      s_post_cb[i](POWER_STATE_IDLE, s_state);
    }
  }
}

PowerState_t power_manager_get_current_state(void) { return s_state; }
