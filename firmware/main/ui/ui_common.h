/**
 * ui_common: display + touch bring-up for the Waveshare
 * ESP32-C6-Touch-LCD-1.47, using the official vendored BSP
 * (firmware/components/esp_bsp), JD9853 display driver
 * (firmware/components/esp_lcd_jd9853) and AXS5106L touch driver
 * (firmware/components/esp_lcd_touch_axs5106), wired up via Espressif's
 * esp_lvgl_port managed component. Ported from the official
 * "03_lvgl_example" ESP-IDF demo (see
 * specs/001-coffee-bean-doser/research.md section 2) - pin numbers and the
 * display/touch driver stack are confirmed, not guessed.
 *
 * NOTE: the GPIOs chosen for the HX711 (weight_reader.c) and the servo PWM
 * (servo_control.c) are NOT part of the official demo (which has no load
 * cell or servo) - they were picked among GPIOs not used by SPI/I2C/touch
 * here, but are NOT yet confirmed against the official schematic
 * (ESP32-C6-Touch-LCD-1.47-Schematic.pdf). Verify before wiring real hardware.
 */
#pragma once
#include <stdbool.h>
#include "lvgl.h"

// Initializes I2C, SPI, the JD9853 display panel, the AXS5106L touch
// controller, backlight, and registers both with LVGL via esp_lvgl_port.
// Must be called once at startup, before any ui_*_screen module is used.
void ui_common_init(void);

// esp_lvgl_port runs LVGL's timer handler in its own internal task, so any
// code (including our own UI task) that calls LVGL API functions from
// outside an LVGL event callback MUST wrap those calls with
// ui_common_lock()/ui_common_unlock().
bool ui_common_lock(uint32_t timeout_ms);
void ui_common_unlock(void);

// ---------------------------------------------------------------------
// Shared dark, Material-Design-inspired look & feel. All ui_*_screen
// modules build on top of this instead of styling widgets ad-hoc, so the
// whole app stays visually consistent. Colors follow Material dark theme
// guidance (dark grey surfaces layered over a near-black background, a
// single warm accent for primary actions, a desaturated red for errors).
// ---------------------------------------------------------------------
#define UI_COLOR_BG lv_color_hex(0x121212)          // screen background
#define UI_COLOR_SURFACE lv_color_hex(0x1E1E1E)      // cards / grouped rows
#define UI_COLOR_SURFACE_ALT lv_color_hex(0x2A2A2A)  // secondary buttons, steppers
#define UI_COLOR_SURFACE_PRESSED lv_color_hex(0x383838)
#define UI_COLOR_PRIMARY lv_color_hex(0xE8A33D)      // coffee-amber accent (Start/Confirm)
#define UI_COLOR_PRIMARY_PRESSED lv_color_hex(0xC98A2C)
#define UI_COLOR_ON_PRIMARY lv_color_hex(0x201400)
#define UI_COLOR_TEXT lv_color_hex(0xECECEC)         // high-emphasis text
#define UI_COLOR_TEXT_MUTED lv_color_hex(0x9C9C9C)   // captions / labels
#define UI_COLOR_ERROR lv_color_hex(0xB3261E)
#define UI_COLOR_ON_ERROR lv_color_hex(0xFFFFFF)

// Applies the dark screen background + default padding. Call once right
// after lv_obj_create(NULL) for every screen.
void ui_common_style_screen(lv_obj_t *screen);

// Rounded, flat "surface" panel/card used to visually group content.
void ui_common_style_card(lv_obj_t *obj);

// Filled accent button for the single primary action on a screen
// (Start/Confirmar). High contrast text via UI_COLOR_ON_PRIMARY.
void ui_common_style_primary_btn(lv_obj_t *btn);

// Low-emphasis "tonal" button for secondary actions (Config/Balanca/
// Cancelar/+/-). Never place two of these touching each other - callers
// are responsible for spacing via flex layouts (gap), not manual offsets.
void ui_common_style_secondary_btn(lv_obj_t *btn);

// Typography helpers (Montserrat 14/20/24 are the only sizes compiled in,
// see sdkconfig.defaults CONFIG_LV_FONT_MONTSERRAT_*).
void ui_common_style_caption(lv_obj_t *label);  // 14px, muted - secondary info
void ui_common_style_title(lv_obj_t *label);    // 20px, high emphasis - headings
void ui_common_style_value(lv_obj_t *label);    // 24px, high emphasis - big readouts

