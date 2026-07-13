#include "ui_scale_screen.h"
#include <stdio.h>
#include "lvgl.h"
#include "scale_mode.h"
#include "ui_common.h"
#include "ui_dose_screen.h"

static lv_obj_t *s_screen;
static lv_obj_t *s_weight_label;

static void tare_btn_event_cb(lv_event_t *e) {
    (void)e;
    scale_mode_tare(); // FR-018
}

static void exit_btn_event_cb(lv_event_t *e) {
    (void)e;
    scale_mode_exit(); // FR-019
    ui_dose_screen_show();
}

static lv_obj_t *build_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    ui_common_style_screen(screen);

    // Same left-card / right-actions split as the dose screen, for visual
    // consistency between screens.
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(screen, 8, 0);

    lv_obj_t *weight_card = lv_obj_create(screen);
    ui_common_style_card(weight_card);
    lv_obj_set_flex_grow(weight_card, 1);
    lv_obj_set_height(weight_card, lv_pct(100));
    lv_obj_set_flex_flow(weight_card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(weight_card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                           LV_FLEX_ALIGN_CENTER);

    lv_obj_t *caption = lv_label_create(weight_card);
    ui_common_style_caption(caption);
    lv_label_set_text(caption, "Modo balanca");

    s_weight_label = lv_label_create(weight_card);
    ui_common_style_value(s_weight_label);
    lv_obj_set_style_pad_top(s_weight_label, 4, 0);

    lv_obj_t *actions_col = lv_obj_create(screen);
    lv_obj_set_style_bg_opa(actions_col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(actions_col, 0, 0);
    lv_obj_set_style_pad_all(actions_col, 0, 0);
    lv_obj_clear_flag(actions_col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_width(actions_col, 108);
    lv_obj_set_height(actions_col, lv_pct(100));
    lv_obj_set_flex_flow(actions_col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(actions_col, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START,
                           LV_FLEX_ALIGN_START);

    lv_obj_t *tare_btn = lv_btn_create(actions_col);
    ui_common_style_primary_btn(tare_btn);
    lv_obj_set_width(tare_btn, lv_pct(100));
    lv_obj_set_flex_grow(tare_btn, 1);
    lv_obj_add_event_cb(tare_btn, tare_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *tare_label = lv_label_create(tare_btn);
    lv_label_set_text(tare_label, "Tara");
    lv_obj_center(tare_label);

    lv_obj_t *exit_btn = lv_btn_create(actions_col);
    ui_common_style_secondary_btn(exit_btn);
    lv_obj_set_width(exit_btn, lv_pct(100));
    lv_obj_set_flex_grow(exit_btn, 1);
    lv_obj_add_event_cb(exit_btn, exit_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *exit_label = lv_label_create(exit_btn);
    lv_label_set_text(exit_label, "Voltar");
    lv_obj_center(exit_label);

    return screen;
}

void ui_scale_screen_show(void) {
    s_screen = build_screen();
    lv_scr_load(s_screen);
}

void ui_scale_screen_refresh(void) {
    if (!scale_mode_is_active() || s_weight_label == NULL) {
        return;
    }
    char buf[32];
    snprintf(buf, sizeof(buf), "%.1fg", scale_mode_get_displayed_weight_g());
    lv_label_set_text(s_weight_label, buf);
}

