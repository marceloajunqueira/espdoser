#include "dose_cycle.h"
#include <math.h>
#include "device_config.h"
#include "esp_log.h"
#include "servo_control.h"

static const char *TAG = "dose_cycle";

static dose_state_t s_state;
static dose_error_reason_t s_error_reason;
static float s_target_weight_g;
static float s_current_weight_g;
static float s_final_weight_g;
static float s_previous_weight_g;
static uint32_t s_stall_timer_ms;

void dose_cycle_init(void) {
    s_state = DOSE_STATE_IDLE;
    s_error_reason = DOSE_ERROR_NONE;
    s_target_weight_g = 18.0f; // sensible default single-espresso dose
    s_current_weight_g = 0.0f;
    s_final_weight_g = 0.0f;
    s_previous_weight_g = 0.0f;
    s_stall_timer_ms = 0;
}

static float clamp_target(float value) {
    if (value < DOSE_TARGET_WEIGHT_MIN_G) return DOSE_TARGET_WEIGHT_MIN_G;
    if (value > DOSE_TARGET_WEIGHT_MAX_G) return DOSE_TARGET_WEIGHT_MAX_G;
    return value;
}

void dose_cycle_set_target_weight_g(float target_weight_g) {
    // FR-015: ignore changes while a dose is actively running.
    if (s_state == DOSE_STATE_DISPENSING || s_state == DOSE_STATE_FINISHING) {
        ESP_LOGW(TAG, "Ignoring target weight change while dose is active");
        return;
    }
    s_target_weight_g = clamp_target(target_weight_g); // FR-012
}

void dose_cycle_start(void) {
    // FR-009: a new dose cannot begin while one is already active.
    if (s_state == DOSE_STATE_DISPENSING || s_state == DOSE_STATE_FINISHING) {
        ESP_LOGW(TAG, "Start ignored - dose already in progress");
        return;
    }

    // FR-008: pressing Start again automatically clears any prior error.
    s_error_reason = DOSE_ERROR_NONE;
    s_final_weight_g = 0.0f;
    s_stall_timer_ms = 0;

    // FR-011: auto-tare before every new dose (caller is expected to have
    // already invoked weight_reader_tare() - see main.c wiring - since this
    // module intentionally has no direct hardware dependency).
    s_previous_weight_g = 0.0f;
    s_current_weight_g = 0.0f;

    s_state = DOSE_STATE_DISPENSING;
    ESP_LOGI(TAG, "Dose started, target=%.1fg", s_target_weight_g);
}

static void enter_error(dose_error_reason_t reason) {
    servo_control_stop();
    s_state = DOSE_STATE_ERROR;
    s_error_reason = reason;
    ESP_LOGW(TAG, "Dose entering ERROR state, reason=%d", (int)reason);
}

int8_t dose_cycle_tick(float latest_weight_g, bool weight_reading_valid, bool weight_is_stable,
                        uint32_t elapsed_ms_since_last_tick) {
    if (s_state != DOSE_STATE_DISPENSING && s_state != DOSE_STATE_FINISHING) {
        return 0; // servo stays stopped outside an active dose
    }

    // FR-013(b): sensor became invalid/unstable mid-dose.
    if (!weight_reading_valid) {
        enter_error(DOSE_ERROR_SENSOR_INVALID);
        return 0;
    }

    // FR-016: abrupt weight drop back toward zero => container removed.
    if (s_previous_weight_g - latest_weight_g >= DOSE_CONTAINER_REMOVED_DROP_G) {
        enter_error(DOSE_ERROR_CONTAINER_REMOVED);
        return 0;
    }

    float delta = latest_weight_g - s_previous_weight_g;
    s_previous_weight_g = latest_weight_g;
    s_current_weight_g = latest_weight_g;

    // FR-013(a): stall/empty-hopper timeout.
    if (delta < DOSE_MIN_PERCEPTIBLE_INCREASE_G) {
        s_stall_timer_ms += elapsed_ms_since_last_tick;
        if (s_stall_timer_ms >= DOSE_STALL_TIMEOUT_MS) {
            enter_error(DOSE_ERROR_STALL_TIMEOUT);
            return 0;
        }
    } else {
        s_stall_timer_ms = 0;
    }

    float remaining = s_target_weight_g - s_current_weight_g;

    if (remaining <= DOSE_TOLERANCE_G) {
        // Target reached: stop and wait for the reading to stabilize before
        // registering the final weight (FR-007).
        servo_control_stop();
        s_state = DOSE_STATE_FINISHING;
        if (weight_is_stable) {
            s_final_weight_g = s_current_weight_g;
            s_state = DOSE_STATE_DONE;
            ESP_LOGI(TAG, "Dose done, final=%.2fg (target=%.1fg)", s_final_weight_g,
                     s_target_weight_g);
        }
        return 0;
    }

    device_config_t cfg = device_config_get();
    uint8_t speed_pct = servo_control_compute_ramp_speed_percent(
        remaining, DOSE_FINISHING_THRESHOLD_G, cfg.servo_min_speed_pct, cfg.servo_max_speed_pct);

    s_state = (remaining <= DOSE_FINISHING_THRESHOLD_G) ? DOSE_STATE_FINISHING
                                                         : DOSE_STATE_DISPENSING;
    return (int8_t)speed_pct;
}

dose_state_t dose_cycle_get_state(void) {
    return s_state;
}

float dose_cycle_get_target_weight_g(void) {
    return s_target_weight_g;
}

float dose_cycle_get_current_weight_g(void) {
    return s_current_weight_g;
}

float dose_cycle_get_final_weight_g(void) {
    return s_final_weight_g;
}

dose_error_reason_t dose_cycle_get_error_reason(void) {
    return s_error_reason;
}
