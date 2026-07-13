/**
 * Contract: dose_cycle module
 *
 * State machine that drives a single dosing cycle: FR-001 to FR-016.
 * This header describes the public interface other modules (UI, main)
 * depend on. It is a design contract, not the final implementation file.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    DOSE_STATE_IDLE = 0,
    DOSE_STATE_DISPENSING,
    DOSE_STATE_FINISHING,
    DOSE_STATE_DONE,
    DOSE_STATE_ERROR,
} dose_state_t;

typedef enum {
    DOSE_ERROR_NONE = 0,
    DOSE_ERROR_STALL_TIMEOUT,      // FR-013: 10s without perceptible weight increase
    DOSE_ERROR_SENSOR_INVALID,     // FR-013: HX711 reading invalid/unstable
    DOSE_ERROR_CONTAINER_REMOVED,  // FR-016: abrupt weight drop back to ~zero
} dose_error_reason_t;

// Initializes the dose cycle state machine (state = IDLE).
void dose_cycle_init(void);

// Sets the target weight in grams. Rejected (no-op) if state is DISPENSING
// or FINISHING (FR-015). Value MUST already be clamped to [5.0, 50.0] by the
// caller (UI stepper control, FR-012).
void dose_cycle_set_target_weight_g(float target_weight_g);

// Handles the "Start" control. From IDLE/DONE/ERROR, transitions to
// DISPENSING (taring the scale first, FR-011) and clears any prior error
// (FR-008). No-op if already DISPENSING/FINISHING (FR-009).
void dose_cycle_start(void);

// Must be called periodically (e.g. every weight sample) from the
// high-priority control task. Drives state transitions based on the latest
// weight reading and elapsed time.
void dose_cycle_tick(float latest_weight_g, bool weight_reading_valid,
                      uint32_t elapsed_ms_since_last_tick);

dose_state_t dose_cycle_get_state(void);
float dose_cycle_get_target_weight_g(void);
float dose_cycle_get_current_weight_g(void);
float dose_cycle_get_final_weight_g(void); // valid only when state == DONE
dose_error_reason_t dose_cycle_get_error_reason(void); // valid only when state == ERROR
