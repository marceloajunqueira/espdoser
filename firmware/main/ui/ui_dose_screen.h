/**
 * ui_dose_screen: main screen - target weight display + stepper, live
 * current weight, "Start" button, final weight/diff display, and entry
 * points to scale mode and configuration (FR-001, FR-002, FR-003, FR-008,
 * FR-010, FR-012, FR-024).
 */
#pragma once
#include "lvgl.h"

// Creates the screen (as a child of the given parent, or as its own
// lv_obj if parent is NULL) and loads it as the active LVGL screen.
void ui_dose_screen_init(void);

// Re-loads the already-created dose screen as the active LVGL screen
// (used when returning from scale mode / config flow, FR-019/FR-020).
void ui_dose_screen_show(void);

// Refreshes all dynamic labels from dose_cycle state. Call periodically
// (e.g. every UI task tick).
void ui_dose_screen_refresh(void);
