#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { POWER_STATE_ACTIVE, POWER_STATE_IDLE } PowerState_t;

typedef void (*power_state_change_callback_t)(PowerState_t from,
                                              PowerState_t to);

void power_manager_init(void);
bool power_manager_register_callbacks(
    power_state_change_callback_t pre_sleep_cb,
    power_state_change_callback_t post_wakeup_cb);
void power_manager_notify_activity(void);
void power_manager_run_slice(void);
PowerState_t power_manager_get_current_state(void);

#endif  // POWER_MANAGER_H
