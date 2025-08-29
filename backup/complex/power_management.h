// src/power_management.h
#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <stdbool.h>
#include <stdint.h>

/** Power states supported: ACTIVE or IDLE (WFI). */
typedef enum { POWER_STATE_ACTIVE, POWER_STATE_IDLE } PowerState_t;

/** Callback signature for sleep transitions. */
typedef void (*power_state_change_callback_t)(PowerState_t from,
                                              PowerState_t to);

/**
 * Initialize the power manager: clears state and callback list.
 */
void power_manager_init(void);

/**
 * Register pre-sleep and post-wakeup callbacks.
 * @return true if callback slot assigned; false if max callbacks reached.
 */
bool power_manager_register_callbacks(
    power_state_change_callback_t pre_sleep_cb,
    power_state_change_callback_t post_wakeup_cb);

/**
 * Notify the manager that activity occurred (resets idle counter).
 */
void power_manager_notify_activity(void);

/**
 * Called in main loop when no activity—may enter WFI.
 */
void power_manager_run_slice(void);

/**
 * Query current power state.
 */
PowerState_t power_manager_get_current_state(void);

#endif  // POWER_MANAGER_H
