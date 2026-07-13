/**
 * ui_alert: error overlay shown on DOSE_STATE_ERROR (FR-013, FR-016).
 * Dismissed automatically when the user presses "Start" again (FR-008) -
 * this module has no explicit "OK"/dismiss button.
 */
#pragma once
#include "dose_cycle.h"
#include "lvgl.h"

void ui_alert_init(lv_obj_t *parent);

// Shows/hides the overlay and updates its message based on the current
// dose_cycle error reason. Call periodically from the UI refresh loop.
void ui_alert_refresh(void);
