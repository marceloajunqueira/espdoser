/**
 * Contract: weight_reader module
 *
 * Reads and filters the HX711 + load cell, providing tare, calibration and
 * stability detection: FR-005, FR-007, FR-011, FR-013, FR-014, FR-017,
 * FR-018.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Initializes the bit-banged HX711 driver (GPIO clock/data pins) and loads
// calibration_factor / tare_offset from device_config.
void weight_reader_init(void);

// Returns the latest filtered weight reading in grams (post-tare,
// post-calibration). Safe to call frequently (e.g. every control loop tick).
float weight_reader_get_grams(void);

// Returns false if the HX711 reading is invalid/unstable (e.g. timeout
// reading the 24-bit frame, out-of-range raw value) — triggers
// DOSE_ERROR_SENSOR_INVALID (FR-013).
bool weight_reader_is_valid(void);

// Returns true once consecutive readings have settled within a small
// tolerance window for a short settling period (FR-007). Used to decide
// when to register the final dose weight and when scale-mode readings are
// "stable".
bool weight_reader_is_stable(void);

// Zeroes the current load as the new reference point (FR-011 auto-tare
// before dosing, FR-018 manual tare in scale mode).
void weight_reader_tare(void);

// Recomputes and persists (via device_config) a new calibration_factor
// given a known reference weight placed on the load cell (FR-014).
void weight_reader_calibrate(float known_reference_weight_g);
