/**
 * weight_reader: wraps the HX711 driver + device_config to expose filtered,
 * calibrated, tared weight readings, plus tare/calibrate/stability helpers.
 * See specs/001-coffee-bean-doser/contracts/weight_reader.h for the design
 * contract (FR-005, FR-007, FR-011, FR-013, FR-014, FR-017, FR-018).
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Initializes the bit-banged HX711 driver (GPIO clock/data pins) and loads
// calibration_factor / tare_offset from device_config. Must be called after
// device_config_load().
void weight_reader_init(void);

// Must be called periodically (e.g. from the high-priority control task) to
// poll the HX711 for a new sample and update the internal filtered value
// and stability window. No-op (keeps last value) if no new sample is ready.
void weight_reader_poll(void);

// Returns the latest filtered weight reading in grams (post-tare,
// post-calibration).
float weight_reader_get_grams(void);

// Returns false if the HX711 reading is invalid/unstable (e.g. read
// timeout) - triggers DOSE_ERROR_SENSOR_INVALID (FR-013).
bool weight_reader_is_valid(void);

// Returns true once consecutive readings have settled within a small
// tolerance window for a short settling period (FR-007). Used to decide
// when to register the final dose weight and when scale-mode readings are
// "stable" (SC-007).
bool weight_reader_is_stable(void);

// Zeroes the current load as the new reference point (FR-011 auto-tare
// before dosing, FR-018 manual tare in scale mode).
void weight_reader_tare(void);

// Recomputes and persists (via device_config) a new calibration_factor
// given a known reference weight placed on the load cell (FR-014).
void weight_reader_calibrate(float known_reference_weight_g);

// Pure helper (no hardware access): returns true if all `count` samples in
// `window` stay within `tolerance_g` of each other. Exposed for unit
// testing the stability-detection algorithm without a physical HX711 (FR-007).
bool weight_reader_stability_check(const float *window, int count, float tolerance_g);
