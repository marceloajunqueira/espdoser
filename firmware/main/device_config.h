/**
 * device_config: NVS-backed persistence for calibration factor, tare offset
 * and servo min/max speed. See specs/001-coffee-bean-doser/contracts/device_config.h
 * for the design contract and research.md section 9 for default values.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float calibration_factor;
    int32_t tare_offset;
    uint8_t servo_min_speed_pct; // >= DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT (FR-023)
    uint8_t servo_max_speed_pct; // > servo_min_speed_pct (FR-023)
} device_config_t;

// Minimum floor enforced for servo_min_speed_pct (FR-023): prevents 0%,
// which would otherwise make the dispenser appear stalled during
// finishing and falsely trigger the FR-013 stall timeout.
#define DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT 5

// Defaults applied on first boot / when NVS has no prior value
// (research.md section 9).
#define DEVICE_CONFIG_DEFAULT_SERVO_MAX_SPEED_PCT 100
#define DEVICE_CONFIG_DEFAULT_SERVO_MIN_SPEED_PCT 20
#define DEVICE_CONFIG_DEFAULT_CALIBRATION_FACTOR 1.0f
#define DEVICE_CONFIG_DEFAULT_TARE_OFFSET 0

// Loads configuration from NVS into RAM at startup. If no prior
// configuration exists, applies and persists the documented defaults.
void device_config_load(void);

// Returns a read-only snapshot of the currently active configuration.
device_config_t device_config_get(void);

// Validates and persists a new servo_min_speed_pct / servo_max_speed_pct
// pair. Returns false (no changes applied) if min >= max or
// min < DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT (FR-023), true otherwise.
bool device_config_set_servo_speed_limits(uint8_t min_speed_pct, uint8_t max_speed_pct);

// Persists a new calibration_factor computed by weight_reader_calibrate().
void device_config_set_calibration_factor(float calibration_factor);

// Persists a new tare_offset.
void device_config_set_tare_offset(int32_t tare_offset);
