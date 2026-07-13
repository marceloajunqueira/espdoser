#include "ui_common.h"
#include "bsp_display.h"
#include "bsp_i2c.h"
#include "bsp_spi.h"
#include "bsp_touch.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"
#include "esp_lvgl_port.h"

static const char *TAG = "ui_common";

// Panel is 172x320 in its native (portrait) raster. The enclosure mounts
// it in LANDSCAPE, so we rotate 90 degrees via MADCTL (swap_xy + a mirror
// bit) and swap the H/V resolution + gap axes to match - see the 4-way
// switch this was ported from in the official demo's app_lvgl_init().
// The x_gap/y_gap swap (34,0) -> (0,34) is forced by the JD9853's fixed
// 240-wide controller RAM (240-172=68, centered as 34px each side); which
// physical edge ends up "up" depends on mirror_x/mirror_y, which cannot be
// verified without the real panel. If the image comes out upside-down or
// mirrored after flashing, change LCD_ROTATION below to 270 (this flips
// both the display MADCTL bits and, via bsp_touch_init(), the touch
// transform together) - no other code needs to change.
#define LCD_ROTATION 90 // 90 or 270 (landscape); touch bsp also supports 0/180
#define LCD_NATIVE_H_RES 172 // native panel raster, always passed to bsp_touch_init
#define LCD_NATIVE_V_RES 320
#define LCD_H_RES LCD_NATIVE_V_RES // 320: landscape width shown to LVGL
#define LCD_V_RES LCD_NATIVE_H_RES // 172: landscape height shown to LVGL
#define LCD_DRAW_BUFF_HEIGHT 50

static esp_lcd_panel_io_handle_t s_io_handle;
static esp_lcd_panel_handle_t s_panel_handle;
static esp_lcd_touch_handle_t s_touch_handle;

void ui_common_init(void) {
    i2c_master_bus_handle_t i2c_bus_handle = bsp_i2c_init();
    bsp_spi_init();

    bsp_display_init(&s_io_handle, &s_panel_handle, LCD_H_RES * LCD_DRAW_BUFF_HEIGHT);
    bsp_touch_init(&s_touch_handle, i2c_bus_handle, LCD_NATIVE_H_RES, LCD_NATIVE_V_RES,
                   /*rotation=*/LCD_ROTATION);

#if LCD_ROTATION == 90
    static const bool swap_xy = true, mirror_x = true, mirror_y = false;
    static const int gap_x = 0, gap_y = 34;
#elif LCD_ROTATION == 270
    static const bool swap_xy = true, mirror_x = false, mirror_y = true;
    static const int gap_x = 0, gap_y = 34;
#else
#error "LCD_ROTATION must be 90 or 270 for a landscape mount"
#endif

    const lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,
        .task_stack = 1024 * 10,
        .task_affinity = -1,
        .task_max_sleep_ms = 500,
        .timer_period_ms = 5,
    };
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_cfg));

    lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = s_io_handle,
        .panel_handle = s_panel_handle,
        .buffer_size = LCD_H_RES * LCD_DRAW_BUFF_HEIGHT,
        .double_buffer = 1,
        .hres = LCD_H_RES,
        .vres = LCD_V_RES,
        .monochrome = false,
        .rotation =
            {
                .swap_xy = swap_xy,
                .mirror_x = mirror_x,
                .mirror_y = mirror_y,
            },
        .flags =
            {
                .buff_dma = true,
            },
    };
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(s_panel_handle, gap_x, gap_y));
    lv_disp_t *disp = lvgl_port_add_disp(&disp_cfg);

    const lvgl_port_touch_cfg_t touch_cfg = {
        .disp = disp,
        .handle = s_touch_handle,
    };
    lvgl_port_add_touch(&touch_cfg);

    bsp_display_brightness_init();
    bsp_display_set_brightness(80); // panel manual forbids 100% backlight duty

    // Force LVGL's built-in "default" theme into its dark variant with our
    // coffee-amber accent, regardless of the CONFIG_LV_THEME_DEFAULT_DARK
    // Kconfig setting - keeps the dark Material look reliable even if
    // sdkconfig gets regenerated from a stale sdkconfig.defaults.
    lv_theme_default_init(disp, UI_COLOR_PRIMARY, UI_COLOR_SURFACE_ALT, /*dark=*/true,
                           &lv_font_montserrat_14);

    ESP_LOGI(TAG, "Display + touch initialized (%dx%d landscape, JD9853 + AXS5106L)", LCD_H_RES,
              LCD_V_RES);
}

bool ui_common_lock(uint32_t timeout_ms) {
    return lvgl_port_lock(timeout_ms);
}

void ui_common_unlock(void) {
    lvgl_port_unlock();
}

void ui_common_style_screen(lv_obj_t *screen) {
    lv_obj_set_style_bg_color(screen, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 6, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
}

void ui_common_style_card(lv_obj_t *obj) {
    lv_obj_set_style_bg_color(obj, UI_COLOR_SURFACE, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 10, 0);
    lv_obj_set_style_pad_all(obj, 8, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

void ui_common_style_primary_btn(lv_obj_t *btn) {
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_bg_color(btn, UI_COLOR_PRIMARY, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, UI_COLOR_PRIMARY_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btn, UI_COLOR_SURFACE_ALT, LV_STATE_DISABLED);
    lv_obj_set_style_text_color(btn, UI_COLOR_ON_PRIMARY, 0);
    lv_obj_set_style_text_color(btn, UI_COLOR_TEXT_MUTED, LV_STATE_DISABLED);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
}

void ui_common_style_secondary_btn(lv_obj_t *btn) {
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_bg_color(btn, UI_COLOR_SURFACE_ALT, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, UI_COLOR_SURFACE_PRESSED, LV_STATE_PRESSED);
    lv_obj_set_style_text_color(btn, UI_COLOR_TEXT, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
}

void ui_common_style_caption(lv_obj_t *label) {
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_MUTED, 0);
}

void ui_common_style_title(lv_obj_t *label) {
    lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT, 0);
}

void ui_common_style_value(lv_obj_t *label) {
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT, 0);
}

