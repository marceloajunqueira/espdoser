/**
 * dose_cycle: state machine driving a single dosing cycle (FR-001 to
 * FR-016). See specs/001-coffee-bean-doser/contracts/dose_cycle.h and
 * specs/001-coffee-bean-doser/data-model.md (DoseCycle) for the design
 * contract.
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
    DOSE_ERROR_STALL_TIMEOUT,     // FR-013(a): 10s without perceptible weight increase
    DOSE_ERROR_SENSOR_INVALID,    // FR-013(b): HX711 reading invalid/unstable
    DOSE_ERROR_CONTAINER_REMOVED, // FR-016: abrupt weight drop back to ~zero
} dose_error_reason_t;

#define DOSE_TARGET_WEIGHT_MIN_G 5.0f
#define DOSE_TARGET_WEIGHT_MAX_G 50.0f
#define DOSE_TARGET_WEIGHT_STEP_G 0.5f
#define DOSE_TOLERANCE_G 0.3f
#define DOSE_STALL_TIMEOUT_MS 10000
// Weight remaining below which the "slow finish" ramp begins (FR-006).
#define DOSE_FINISHING_THRESHOLD_G 3.0f
// A weight increase smaller than this, over one control tick, does not
// reset the stall timer (filters out sensor noise).
#define DOSE_MIN_PERCEPTIBLE_INCREASE_G 0.05f
// A weight drop larger than this within one tick is treated as the
// container being removed (FR-016), not normal measurement noise.
#define DOSE_CONTAINER_REMOVED_DROP_G 3.0f

void dose_cycle_init(void);

// Sets the target weight in grams. Rejected (no-op) if state is DISPENSING
// or FINISHING (FR-015). Value is clamped to
// [DOSE_TARGET_WEIGHT_MIN_G, DOSE_TARGET_WEIGHT_MAX_G] (FR-012).
void dose_cycle_set_target_weight_g(float target_weight_g);

// Handles the "Start" control. From IDLE/DONE/ERROR, transitions to
// DISPENSING (taring the scale first, FR-011) and clears any prior error
// (FR-008). No-op if already DISPENSING/FINISHING (FR-009).
void dose_cycle_start(void);

// Must be called periodically (e.g. every weight sample) from the
// high-priority control task. Drives state transitions based on the latest
// weight reading and elapsed time. `weight_is_stable` should reflect
// weight_reader_is_stable() at the time of the call (FR-007). Returns the
// servo speed (signed percent, positive = dispensing direction) the caller
// should apply.
int8_t dose_cycle_tick(float latest_weight_g, bool weight_reading_valid, bool weight_is_stable,
                        uint32_t elapsed_ms_since_last_tick);

dose_state_t dose_cycle_get_state(void);
float dose_cycle_get_target_weight_g(void);
float dose_cycle_get_current_weight_g(void);
float dose_cycle_get_final_weight_g(void); // valid only when state == DONE
dose_error_reason_t dose_cycle_get_error_reason(void); // valid only when state == ERROR
