/**
 * ui_config_pages: paginated configuration wizard UI - one adjustable
 * value per page (velocidade minima, velocidade maxima, calibracao) with
 * +/- controls and confirm/cancel (FR-020, FR-021).
 */
#pragma once

// Shows the configuration flow screen (call after config_flow_enter()
// succeeds), starting on whatever page config_flow currently points to.
void ui_config_pages_show(void);

// Refreshes the current page's label/value. Call periodically while the
// config flow is active.
void ui_config_pages_refresh(void);
