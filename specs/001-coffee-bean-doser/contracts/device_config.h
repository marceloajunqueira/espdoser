/**
 * Contract: device_config module
 *
 * NVS-backed persistence for calibration factor, tare offset and servo
 * min/max speed: FR-020 to FR-025.
 */
#pragma once
#include <stdint.h>

typedef struct {
    float calibration_factor;
    int32_t tare_offset;
    uint8_t servo_min_speed_pct; // >= 5 (FR-023 floor)
    uint8_t servo_max_speed_pct; // > servo_min_speed_pct (FR-023)
} device_config_t;

// Loads configuration from NVS into RAM at startup. If no prior
// configuration exists, applies and persists the defaults documented in
// research.md section 9 (servo_max_speed_pct=100, servo_min_speed_pct=20,
// calibration_factor=1.0, tare_offset=0).
void device_config_load(void);

// Returns a read-only snapshot of the currently active configuration.
device_config_t device_config_get(void);

// Validates and persists a new servo_min_speed_pct / servo_max_speed_pct
// pair. Returns false (no changes applied) if min >= max or min < 5
// (FR-023), true otherwise.
bool device_config_set_servo_speed_limits(uint8_t min_speed_pct,
                                           uint8_t max_speed_pct);

// Persists a new calibration_factor computed by weight_reader_calibrate().
void device_config_set_calibration_factor(float calibration_factor);

// Persists a new tare_offset.
void device_config_set_tare_offset(int32_t tare_offset);
