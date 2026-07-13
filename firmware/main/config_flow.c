#include "config_flow.h"
#include "device_config.h"
#include "dose_cycle.h"
#include "esp_log.h"
#include "weight_reader.h"

static const char *TAG = "config_flow";

static bool s_active = false;
static config_page_t s_current_page = CONFIG_PAGE_MIN_SPEED;

// Pending (unconfirmed) working copy - discarded on cancel (FR-025).
static uint8_t s_pending_min_speed_pct;
static uint8_t s_pending_max_speed_pct;
static float s_pending_calibration_reference_g;

static bool dose_is_active(void) {
    dose_state_t state = dose_cycle_get_state();
    return state == DOSE_STATE_DISPENSING || state == DOSE_STATE_FINISHING;
}

bool config_flow_enter(void) {
    // FR-024: blocked while a dose is in progress.
    if (dose_is_active()) {
        ESP_LOGW(TAG, "Cannot enter config flow while a dose is active");
        return false;
    }
    device_config_t cfg = device_config_get();
    s_pending_min_speed_pct = cfg.servo_min_speed_pct;
    s_pending_max_speed_pct = cfg.servo_max_speed_pct;
    s_pending_calibration_reference_g = 0.0f;
    s_current_page = CONFIG_PAGE_MIN_SPEED;
    s_active = true;
    return true;
}

void config_flow_cancel(void) {
    // FR-025: discard pending values, nothing is persisted here.
    s_active = false;
}

bool config_flow_is_active(void) {
    return s_active;
}

config_page_t config_flow_get_current_page(void) {
    return s_current_page;
}

void config_flow_adjust_current_page(float delta) {
    switch (s_current_page) {
        case CONFIG_PAGE_MIN_SPEED: {
            int v = (int)s_pending_min_speed_pct + (int)delta;
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            s_pending_min_speed_pct = (uint8_t)v;
            break;
        }
        case CONFIG_PAGE_MAX_SPEED: {
            int v = (int)s_pending_max_speed_pct + (int)delta;
            if (v < 0) v = 0;
            if (v > 100) v = 100;
            s_pending_max_speed_pct = (uint8_t)v;
            break;
        }
        case CONFIG_PAGE_CALIBRATION: {
            float v = s_pending_calibration_reference_g + delta;
            if (v < 0.0f) v = 0.0f;
            s_pending_calibration_reference_g = v;
            break;
        }
        default:
            break;
    }
}

float config_flow_get_current_page_value(void) {
    switch (s_current_page) {
        case CONFIG_PAGE_MIN_SPEED: return (float)s_pending_min_speed_pct;
        case CONFIG_PAGE_MAX_SPEED: return (float)s_pending_max_speed_pct;
        case CONFIG_PAGE_CALIBRATION: return s_pending_calibration_reference_g;
        default: return 0.0f;
    }
}

bool config_flow_confirm_current_page(void) {
    if (!s_active) {
        return false;
    }

    switch (s_current_page) {
        case CONFIG_PAGE_MIN_SPEED:
        case CONFIG_PAGE_MAX_SPEED: {
            // FR-023: validated together once both pages have been visited;
            // here we optimistically persist the pair after each page so
            // the flow can be cancelled/resumed per-page (FR-021), and
            // reject if the combination is currently invalid.
            bool ok = device_config_set_servo_speed_limits(s_pending_min_speed_pct,
                                                            s_pending_max_speed_pct);
            if (!ok) {
                ESP_LOGW(TAG, "Rejected speed limits min=%u max=%u", s_pending_min_speed_pct,
                         s_pending_max_speed_pct);
                return false;
            }
            break;
        }
        case CONFIG_PAGE_CALIBRATION: {
            if (s_pending_calibration_reference_g > 0.0f) {
                weight_reader_calibrate(s_pending_calibration_reference_g); // FR-014
            }
            break;
        }
        default:
            break;
    }

    if (s_current_page == CONFIG_PAGE_COUNT - 1) {
        s_active = false; // flow complete, return to main screen (FR-020)
    } else {
        s_current_page = (config_page_t)((int)s_current_page + 1);
    }
    return true;
}
