/**
 * Contract: servo_control module
 *
 * Wraps the LEDC-based PWM generation for the continuous-rotation digital
 * servo: FR-004, FR-006, FR-023.
 */
#pragma once
#include <stdint.h>

// Initializes the LEDC peripheral/channel used to drive the servo signal
// (50Hz standard RC pulse). Must be called once at startup.
void servo_control_init(void);

// Sets rotation speed as a signed percentage: negative = one direction,
// positive = the other, 0 = stopped. Magnitude MUST be within
// [servo_min_speed_pct, servo_max_speed_pct] from device_config, except 0
// which always means fully stopped.
void servo_control_set_speed_percent(int8_t signed_speed_percent);

// Immediately stops the servo (equivalent to speed 0). Used on DONE/ERROR
// transitions (FR-007, FR-013, FR-016).
void servo_control_stop(void);

// Computes the servo speed (magnitude, 0-100) for the "slow finish" ramp
// given the remaining weight to dispense and the configured min/max speed.
// Pure function, unit-testable without hardware (see research.md Testing).
uint8_t servo_control_compute_ramp_speed_percent(float remaining_weight_g,
                                                  float finishing_threshold_g,
                                                  uint8_t min_speed_pct,
                                                  uint8_t max_speed_pct);
