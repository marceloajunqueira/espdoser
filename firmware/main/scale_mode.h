/**
 * scale_mode: standalone "common scale" mode with live weight + tare,
 * independent of the dosing flow (FR-017, FR-018, FR-019, FR-024). See
 * specs/001-coffee-bean-doser/data-model.md (ScaleModeState).
 */
#pragma once
#include <stdbool.h>
#include "dose_cycle.h"

// Attempts to enter scale mode. Returns false (no-op) if a dose is
// currently DISPENSING/FINISHING (FR-024).
bool scale_mode_enter(void);

// Exits scale mode, returning to the main dosing screen (FR-019). Does not
// affect the configured target weight.
void scale_mode_exit(void);

bool scale_mode_is_active(void);

// Zeroes the current load as scale mode's own local reference point
// (FR-018). Does not affect the dosing tare offset in device_config.
void scale_mode_tare(void);

// Returns the live weight relative to scale mode's local tare point.
float scale_mode_get_displayed_weight_g(void);
