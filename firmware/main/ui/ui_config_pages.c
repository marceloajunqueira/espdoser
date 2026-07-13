#include "ui_config_pages.h"
#include <stdio.h>
#include "config_flow.h"
#include "lvgl.h"
#include "ui_common.h"
#include "ui_dose_screen.h"

static lv_obj_t *s_screen;
static lv_obj_t *s_title_label;
static lv_obj_t *s_value_label;

static float step_for_current_page(void) {
    // Speed pages step by 5 percentage points; calibration page steps by
    // 1g reference-weight increments (user enters the known weight placed
    // on the scale, FR-014).
    return (config_flow_get_current_page() == CONFIG_PAGE_CALIBRATION) ? 1.0f : 5.0f;
}

static void minus_btn_event_cb(lv_event_t *e) {
    (void)e;
    config_flow_adjust_current_page(-step_for_current_page());
}

static void plus_btn_event_cb(lv_event_t *e) {
    (void)e;
    config_flow_adjust_current_page(step_for_current_page());
}

static void confirm_btn_event_cb(lv_event_t *e) {
    (void)e;
    bool advanced = config_flow_confirm_current_page();
    if (advanced && !config_flow_is_active()) {
        ui_dose_screen_show(); // FR-020: flow complete, back to main screen
    }
}

static void cancel_btn_event_cb(lv_event_t *e) {
    (void)e;
    config_flow_cancel(); // FR-025: discard pending values
    ui_dose_screen_show();
}

static lv_obj_t *create_stepper_btn(lv_obj_t *parent, const char *text, lv_event_cb_t cb) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 40, 40);
    ui_common_style_secondary_btn(btn);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return btn;
}

static lv_obj_t *build_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    ui_common_style_screen(screen);

    // Vertical stack: title, value stepper, bottom action row - all via
    // flex so the confirm/cancel buttons can never overlap regardless of
    // screen height.
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);

    s_title_label = lv_label_create(screen);
    ui_common_style_title(s_title_label);

    lv_obj_t *row = lv_obj_create(screen);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_pad_all(row, 0, 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);

    create_stepper_btn(row, "-", minus_btn_event_cb);
    s_value_label = lv_label_create(row);
    ui_common_style_value(s_value_label);
    create_stepper_btn(row, "+", plus_btn_event_cb);

    lv_obj_t *btn_row = lv_obj_create(screen);
    lv_obj_set_size(btn_row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(btn_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_row, 0, 0);
    lv_obj_set_style_pad_all(btn_row, 0, 0);
    lv_obj_clear_flag(btn_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(btn_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn_row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(btn_row, 12, 0);

    lv_obj_t *cancel_btn = lv_btn_create(btn_row);
    ui_common_style_secondary_btn(cancel_btn);
    lv_obj_set_width(cancel_btn, 120);
    lv_obj_add_event_cb(cancel_btn, cancel_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *cancel_label = lv_label_create(cancel_btn);
    lv_label_set_text(cancel_label, "Cancelar");
    lv_obj_center(cancel_label);

    lv_obj_t *confirm_btn = lv_btn_create(btn_row);
    ui_common_style_primary_btn(confirm_btn);
    lv_obj_set_width(confirm_btn, 120);
    lv_obj_add_event_cb(confirm_btn, confirm_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *confirm_label = lv_label_create(confirm_btn);
    lv_label_set_text(confirm_label, "Confirmar");
    lv_obj_center(confirm_label);

    return screen;
}

void ui_config_pages_show(void) {
    s_screen = build_screen();
    lv_scr_load(s_screen);
    ui_config_pages_refresh();
}

static const char *page_title(config_page_t page) {
    switch (page) {
        case CONFIG_PAGE_MIN_SPEED: return "Velocidade Minima";
        case CONFIG_PAGE_MAX_SPEED: return "Velocidade Maxima";
        case CONFIG_PAGE_CALIBRATION: return "Calibracao da Balanca";
        default: return "";
    }
}

void ui_config_pages_refresh(void) {
    if (!config_flow_is_active() || s_title_label == NULL) {
        return;
    }
    config_page_t page = config_flow_get_current_page();
    lv_label_set_text(s_title_label, page_title(page));

    char buf[32];
    if (page == CONFIG_PAGE_CALIBRATION) {
        snprintf(buf, sizeof(buf), "%.0fg", config_flow_get_current_page_value());
    } else {
        snprintf(buf, sizeof(buf), "%.0f%%", config_flow_get_current_page_value());
    }
    lv_label_set_text(s_value_label, buf);
}

