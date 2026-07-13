#include "ui_dose_screen.h"
#include <stdio.h>
#include "config_flow.h"
#include "dose_cycle.h"
#include "scale_mode.h"
#include "ui_alert.h"
#include "ui_common.h"
#include "ui_config_pages.h"
#include "ui_scale_screen.h"
#include "weight_reader.h"

static lv_obj_t *s_screen;
static lv_obj_t *s_target_label;
static lv_obj_t *s_current_label;
static lv_obj_t *s_result_label;
static lv_obj_t *s_start_btn;
static lv_obj_t *s_start_btn_label;

static void start_btn_event_cb(lv_event_t *e) {
    (void)e;
    // FR-011: auto-tare the scale before every new dose. dose_cycle itself
    // has no direct hardware dependency (kept pure/testable - see
    // dose_cycle.h), so the tare call lives here at the UI/wiring layer.
    if (dose_cycle_get_state() != DOSE_STATE_DISPENSING &&
        dose_cycle_get_state() != DOSE_STATE_FINISHING) {
        weight_reader_tare();
    }
    dose_cycle_start(); // FR-008: also clears any prior error automatically
}

static void weight_minus_event_cb(lv_event_t *e) {
    (void)e;
    float t = dose_cycle_get_target_weight_g() - DOSE_TARGET_WEIGHT_STEP_G;
    dose_cycle_set_target_weight_g(t); // clamped + guarded internally (FR-012, FR-015)
}

static void weight_plus_event_cb(lv_event_t *e) {
    (void)e;
    float t = dose_cycle_get_target_weight_g() + DOSE_TARGET_WEIGHT_STEP_G;
    dose_cycle_set_target_weight_g(t);
}

static void scale_mode_btn_event_cb(lv_event_t *e) {
    (void)e;
    if (scale_mode_enter()) { // FR-024 gate is enforced inside scale_mode_enter()
        ui_scale_screen_show();
    }
}

static void config_btn_event_cb(lv_event_t *e) {
    (void)e;
    if (config_flow_enter()) { // FR-024 gate is enforced inside config_flow_enter()
        ui_config_pages_show();
    }
}

// Small square stepper button ("-" / "+"), styled as a secondary/tonal
// button. Kept in its own helper so the target-weight row's three widgets
// (minus, label, plus) are built identically on both sides.
static lv_obj_t *create_stepper_btn(lv_obj_t *parent, const char *text, lv_event_cb_t cb) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 32, 32);
    ui_common_style_secondary_btn(btn);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return btn;
}

void ui_dose_screen_init(void) {
    s_screen = lv_obj_create(NULL);
    ui_common_style_screen(s_screen);

    // Landscape layout: a left "weight" card (target stepper + current
    // reading + result) and a right column of action buttons, side by
    // side via flex - avoids the manual pixel offsets that used to overlap
    // once the display was rotated to landscape.
    lv_obj_set_flex_flow(s_screen, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_screen, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(s_screen, 8, 0);

    lv_obj_t *weight_card = lv_obj_create(s_screen);
    ui_common_style_card(weight_card);
    lv_obj_set_flex_grow(weight_card, 1);
    lv_obj_set_height(weight_card, lv_pct(100));
    lv_obj_set_flex_flow(weight_card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(weight_card, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);

    lv_obj_t *target_row = lv_obj_create(weight_card);
    lv_obj_set_size(target_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(target_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(target_row, 0, 0);
    lv_obj_set_style_pad_all(target_row, 0, 0);
    lv_obj_clear_flag(target_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(target_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(target_row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);

    create_stepper_btn(target_row, "-", weight_minus_event_cb);
    s_target_label = lv_label_create(target_row);
    ui_common_style_title(s_target_label);
    create_stepper_btn(target_row, "+", weight_plus_event_cb);

    s_current_label = lv_label_create(weight_card);
    ui_common_style_value(s_current_label);

    s_result_label = lv_label_create(weight_card);
    ui_common_style_caption(s_result_label);

    lv_obj_t *actions_col = lv_obj_create(s_screen);
    lv_obj_set_style_bg_opa(actions_col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(actions_col, 0, 0);
    lv_obj_set_style_pad_all(actions_col, 0, 0);
    lv_obj_clear_flag(actions_col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_width(actions_col, 108);
    lv_obj_set_height(actions_col, lv_pct(100));
    lv_obj_set_flex_flow(actions_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(actions_col, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_START);

    s_start_btn = lv_btn_create(actions_col);
    ui_common_style_primary_btn(s_start_btn);
    lv_obj_set_width(s_start_btn, lv_pct(100));
    lv_obj_set_flex_grow(s_start_btn, 1);
    lv_obj_add_event_cb(s_start_btn, start_btn_event_cb, LV_EVENT_CLICKED, NULL);
    s_start_btn_label = lv_label_create(s_start_btn);
    lv_label_set_text(s_start_btn_label, "Start");
    lv_obj_center(s_start_btn_label);

    lv_obj_t *scale_btn = lv_btn_create(actions_col);
    ui_common_style_secondary_btn(scale_btn);
    lv_obj_set_width(scale_btn, lv_pct(100));
    lv_obj_set_flex_grow(scale_btn, 1);
    lv_obj_add_event_cb(scale_btn, scale_mode_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *scale_label = lv_label_create(scale_btn);
    lv_label_set_text(scale_label, "Balanca");
    lv_obj_center(scale_label);

    lv_obj_t *config_btn = lv_btn_create(actions_col);
    ui_common_style_secondary_btn(config_btn);
    lv_obj_set_width(config_btn, lv_pct(100));
    lv_obj_set_flex_grow(config_btn, 1);
    lv_obj_add_event_cb(config_btn, config_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *config_label = lv_label_create(config_btn);
    lv_label_set_text(config_label, "Config");
    lv_obj_center(config_label);

    ui_alert_init(s_screen); // FR-013/FR-016 overlay, hidden unless state == ERROR

    lv_scr_load(s_screen);
}

void ui_dose_screen_show(void) {
    lv_scr_load(s_screen);
}

void ui_dose_screen_refresh(void) {
    char buf[32];

    snprintf(buf, sizeof(buf), "Alvo: %.1fg", dose_cycle_get_target_weight_g());
    lv_label_set_text(s_target_label, buf);

    snprintf(buf, sizeof(buf), "%.1fg", dose_cycle_get_current_weight_g());
    lv_label_set_text(s_current_label, buf);

    dose_state_t state = dose_cycle_get_state();
    bool dose_active = (state == DOSE_STATE_DISPENSING || state == DOSE_STATE_FINISHING);
    if (dose_active) {
        lv_obj_add_state(s_start_btn, LV_STATE_DISABLED);
    } else {
        lv_obj_clear_state(s_start_btn, LV_STATE_DISABLED);
    }

    if (state == DOSE_STATE_DONE) {
        float final_g = dose_cycle_get_final_weight_g();
        float diff = final_g - dose_cycle_get_target_weight_g();
        snprintf(buf, sizeof(buf), "Final: %.2fg (dif %.2fg)", final_g, diff); // FR-010
        lv_label_set_text(s_result_label, buf);
    } else if (state == DOSE_STATE_IDLE) {
        lv_label_set_text(s_result_label, "");
    }

    ui_alert_refresh();
}

