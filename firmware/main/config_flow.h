/**
 * config_flow: paginated setup wizard (one adjustable value per page) for
 * servo min/max speed and load-cell calibration (FR-020, FR-021, FR-024,
 * FR-025). See specs/001-coffee-bean-doser/data-model.md (ConfigFlowState).
 */
#pragma once
#include <stdbool.h>

typedef enum {
    CONFIG_PAGE_MIN_SPEED = 0,
    CONFIG_PAGE_MAX_SPEED,
    CONFIG_PAGE_CALIBRATION,
    CONFIG_PAGE_COUNT,
} config_page_t;

// Attempts to enter the configuration flow. Returns false (no-op) if a dose
// is currently DISPENSING/FINISHING (FR-024). Copies the current
// device_config values into a pending (unsaved) working copy.
bool config_flow_enter(void);

// Cancels the flow, discarding any pending (unconfirmed) values (FR-025).
void config_flow_cancel(void);

bool config_flow_is_active(void);
config_page_t config_flow_get_current_page(void);

// Adjusts the pending value for the current page by `delta` (+/- stepper,
// FR-021). For CONFIG_PAGE_CALIBRATION, delta is interpreted as grams
// (reference weight the user is entering).
void config_flow_adjust_current_page(float delta);

float config_flow_get_current_page_value(void);

// Validates (FR-023 for speed pages) and confirms the current page,
// persisting it and advancing to the next page. For the last page,
// completes the flow and returns to the main screen. Returns false if
// validation rejected the value (flow stays on the same page).
bool config_flow_confirm_current_page(void);
