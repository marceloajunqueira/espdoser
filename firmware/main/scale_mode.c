#include "scale_mode.h"
#include "esp_log.h"
#include "weight_reader.h"

static const char *TAG = "scale_mode";

static bool s_active = false;
static float s_local_tare_offset_g = 0.0f;

static bool dose_is_active(void) {
    dose_state_t state = dose_cycle_get_state();
    return state == DOSE_STATE_DISPENSING || state == DOSE_STATE_FINISHING;
}

bool scale_mode_enter(void) {
    // FR-024: blocked while a dose is in progress.
    if (dose_is_active()) {
        ESP_LOGW(TAG, "Cannot enter scale mode while a dose is active");
        return false;
    }
    s_local_tare_offset_g = weight_reader_get_grams();
    s_active = true;
    return true;
}

void scale_mode_exit(void) {
    s_active = false;
}

bool scale_mode_is_active(void) {
    return s_active;
}

void scale_mode_tare(void) {
    s_local_tare_offset_g = weight_reader_get_grams();
}

float scale_mode_get_displayed_weight_g(void) {
    return weight_reader_get_grams() - s_local_tare_offset_g;
}
