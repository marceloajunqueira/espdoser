#include "hx711.h"
#include "esp_rom_sys.h" // esp_rom_delay_us
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// HX711 timing requirements (datasheet): clock high/low pulses >= 0.2us,
// data valid T2/T4 windows are on the order of a few hundred ns to a few us.
// A conservative 1us half-period keeps well within spec while still giving
// a fast enough per-sample latency (24 bits * 2us + gain pulses ~= 50-60us).
#define HX711_CLOCK_HALF_PERIOD_US 1

void hx711_init(hx711_t *dev, const hx711_config_t *config) {
    dev->clock_pin = config->clock_pin;
    dev->data_pin = config->data_pin;

    switch (config->gain) {
        case HX711_GAIN_128_CHANNEL_A: dev->extra_pulses = 1; break;
        case HX711_GAIN_32_CHANNEL_B:  dev->extra_pulses = 2; break;
        case HX711_GAIN_64_CHANNEL_A:  dev->extra_pulses = 3; break;
        default:                       dev->extra_pulses = 1; break;
    }

    gpio_config_t clock_conf = {
        .pin_bit_mask = 1ULL << dev->clock_pin,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&clock_conf);
    gpio_set_level(dev->clock_pin, 0);

    gpio_config_t data_conf = {
        .pin_bit_mask = 1ULL << dev->data_pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&data_conf);
}

bool hx711_is_ready(const hx711_t *dev) {
    // HX711 pulls DATA low when a conversion result is ready.
    return gpio_get_level(dev->data_pin) == 0;
}

static inline uint32_t hx711_read_bit(const hx711_t *dev) {
    gpio_set_level(dev->clock_pin, 1);
    esp_rom_delay_us(HX711_CLOCK_HALF_PERIOD_US);
    uint32_t bit = gpio_get_level(dev->data_pin);
    gpio_set_level(dev->clock_pin, 0);
    esp_rom_delay_us(HX711_CLOCK_HALF_PERIOD_US);
    return bit;
}

bool hx711_read_raw(hx711_t *dev, int32_t *out_raw_value, uint32_t timeout_ms) {
    TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(timeout_ms);
    while (!hx711_is_ready(dev)) {
        if (xTaskGetTickCount() > deadline) {
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    uint32_t raw = 0;
    for (int i = 0; i < 24; i++) {
        raw = (raw << 1) | hx711_read_bit(dev);
    }
    // Extra clock pulses select the gain/channel for the *next* conversion.
    for (uint8_t i = 0; i < dev->extra_pulses; i++) {
        hx711_read_bit(dev);
    }

    // Sign-extend the 24-bit two's-complement value to 32 bits.
    if (raw & 0x800000) {
        raw |= 0xFF000000;
    }
    *out_raw_value = (int32_t)raw;
    return true;
}

void hx711_power_down(const hx711_t *dev) {
    gpio_set_level(dev->clock_pin, 0);
    gpio_set_level(dev->clock_pin, 1);
    esp_rom_delay_us(70); // datasheet: > 60us holds the chip in power-down
}

void hx711_power_up(const hx711_t *dev) {
    gpio_set_level(dev->clock_pin, 0);
}
