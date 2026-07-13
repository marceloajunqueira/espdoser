/**
 * HX711 bit-banged driver (clock + data GPIO), no third-party dependency.
 *
 * See specs/001-coffee-bean-doser/research.md section 3 for the rationale
 * of implementing this driver in-tree instead of depending on an external
 * component of uncertain maintenance status.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"

typedef enum {
    HX711_GAIN_128_CHANNEL_A = 25, // most common: channel A, gain 128
    HX711_GAIN_32_CHANNEL_B = 26,
    HX711_GAIN_64_CHANNEL_A = 27,
} hx711_gain_t;

typedef struct {
    gpio_num_t clock_pin;
    gpio_num_t data_pin;
    hx711_gain_t gain;
} hx711_config_t;

typedef struct {
    gpio_num_t clock_pin;
    gpio_num_t data_pin;
    uint8_t extra_pulses; // pulses beyond the 24 data bits, selects gain/channel
} hx711_t;

// Configures the GPIOs and remembers the extra clock pulses needed to select
// the requested gain/channel for the *next* conversion.
void hx711_init(hx711_t *dev, const hx711_config_t *config);

// Returns true once the HX711 has a conversion ready (DATA line pulled low).
// Non-blocking - callers should poll this before hx711_read_raw().
bool hx711_is_ready(const hx711_t *dev);

// Blocks (busy-wait, bit-banging the clock) until a conversion is ready or
// timeout_ms elapses, then reads the 24-bit two's-complement raw value.
// Returns false on timeout (no valid reading produced).
bool hx711_read_raw(hx711_t *dev, int32_t *out_raw_value, uint32_t timeout_ms);

// Puts the HX711 to sleep (clock held high >60us) to save power. Optional -
// not required by any functional requirement, provided for completeness.
void hx711_power_down(const hx711_t *dev);
void hx711_power_up(const hx711_t *dev);
