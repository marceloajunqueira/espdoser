/**
 * ui_scale_screen: "modo balanca" screen - live weight + Tare + exit
 * (FR-017, FR-018, FR-019).
 */
#pragma once

// Shows the scale mode screen (call after scale_mode_enter() succeeds).
void ui_scale_screen_show(void);

// Refreshes the live weight label. Call periodically while scale mode is
// active.
void ui_scale_screen_refresh(void);
