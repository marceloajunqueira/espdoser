#include "ui_alert.h"
#include "lvgl.h"
#include "ui_common.h"

static lv_obj_t *s_overlay;
static lv_obj_t *s_label;

void ui_alert_init(lv_obj_t *parent) {
    s_overlay = lv_obj_create(parent);
    // The dose screen's root is a flex container (see ui_dose_screen.c) -
    // without this flag the flex layout would try to lay this full-screen
    // overlay out as a normal child and shove the weight card/buttons
    // aside instead of covering them.
    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_size(s_overlay, lv_pct(100), lv_pct(100));
    lv_obj_set_pos(s_overlay, 0, 0);
    lv_obj_set_style_radius(s_overlay, 0, 0);
    lv_obj_set_style_border_width(s_overlay, 0, 0);
    lv_obj_set_style_bg_color(s_overlay, UI_COLOR_ERROR, 0);
    lv_obj_set_style_bg_opa(s_overlay, LV_OPA_90, 0);
    lv_obj_clear_flag(s_overlay, LV_OBJ_FLAG_SCROLLABLE);

    s_label = lv_label_create(s_overlay);
    ui_common_style_caption(s_label);
    lv_obj_set_style_text_color(s_label, UI_COLOR_ON_ERROR, 0);
    lv_label_set_long_mode(s_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(s_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(s_label, lv_pct(90));
    lv_obj_center(s_label);

    lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
}

static const char *error_message(dose_error_reason_t reason) {
    switch (reason) {
        case DOSE_ERROR_STALL_TIMEOUT:
            return "Travamento ou reservatorio vazio.\nVerifique e aperte Start.";
        case DOSE_ERROR_SENSOR_INVALID:
            return "Falha na leitura da balanca.\nVerifique a celula de carga e aperte Start.";
        case DOSE_ERROR_CONTAINER_REMOVED:
            return "Recipiente removido.\nRecoloque o recipiente e aperte Start.";
        default:
            return "";
    }
}

void ui_alert_refresh(void) {
    if (dose_cycle_get_state() == DOSE_STATE_ERROR) {
        lv_label_set_text(s_label, error_message(dose_cycle_get_error_reason()));
        lv_obj_clear_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(s_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}
