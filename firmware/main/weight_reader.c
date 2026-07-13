#include "weight_reader.h"
#include <math.h>
#include "device_config.h"
#include "esp_log.h"
#include "hx711.h"

static const char *TAG = "weight_reader";

// GPIOs wired to the HX711 module. GPIO1/2/3 (SPI), GPIO14/15/22/23 (LCD),
// GPIO18/19 (I2C/touch) and GPIO20/21 (touch RST/INT) are confirmed used by
// the display/touch BSP (research.md section 2) - GPIO6/7 below are chosen
// as free candidates but NOT yet confirmed against the official schematic
// (ESP32-C6-Touch-LCD-1.47-Schematic.pdf). Verify before wiring real hardware.
#define HX711_CLOCK_GPIO 6
#define HX711_DATA_GPIO 7

#define HX711_READ_TIMEOUT_MS 200
// A reading is "stable" once STABILITY_WINDOW_SAMPLES consecutive samples
// stay within STABILITY_TOLERANCE_G of each other (FR-007, SC-007).
#define STABILITY_WINDOW_SAMPLES 5
#define STABILITY_TOLERANCE_G 0.1f

static hx711_t s_hx711;
static float s_calibration_factor = 1.0f;
static int32_t s_tare_offset = 0;

static float s_last_grams = 0.0f;
static bool s_last_valid = false;

static float s_stability_window[STABILITY_WINDOW_SAMPLES];
static int s_stability_count = 0;
static int s_stability_index = 0;

void weight_reader_init(void) {
    hx711_config_t cfg = {
        .clock_pin = HX711_CLOCK_GPIO,
        .data_pin = HX711_DATA_GPIO,
        .gain = HX711_GAIN_128_CHANNEL_A,
    };
    hx711_init(&s_hx711, &cfg);

    device_config_t device_cfg = device_config_get();
    s_calibration_factor = device_cfg.calibration_factor;
    s_tare_offset = device_cfg.tare_offset;

    s_stability_count = 0;
    s_stability_index = 0;
    ESP_LOGI(TAG, "weight_reader initialized (cal=%.4f tare=%ld)", s_calibration_factor,
             (long)s_tare_offset);
}

static float raw_to_grams(int32_t raw) {
    if (s_calibration_factor == 0.0f) {
        return 0.0f;
    }
    return (float)(raw - s_tare_offset) / s_calibration_factor;
}

static void push_stability_sample(float grams) {
    s_stability_window[s_stability_index] = grams;
    s_stability_index = (s_stability_index + 1) % STABILITY_WINDOW_SAMPLES;
    if (s_stability_count < STABILITY_WINDOW_SAMPLES) {
        s_stability_count++;
    }
}

void weight_reader_poll(void) {
    int32_t raw = 0;
    bool ok = hx711_read_raw(&s_hx711, &raw, HX711_READ_TIMEOUT_MS);
    s_last_valid = ok;
    if (!ok) {
        ESP_LOGW(TAG, "HX711 read timeout - marking reading invalid");
        return;
    }
    s_last_grams = raw_to_grams(raw);
    push_stability_sample(s_last_grams);
}

float weight_reader_get_grams(void) {
    return s_last_grams;
}

bool weight_reader_is_valid(void) {
    return s_last_valid;
}

bool weight_reader_is_stable(void) {
    return weight_reader_stability_check(s_stability_window, s_stability_count,
                                          STABILITY_TOLERANCE_G);
}

bool weight_reader_stability_check(const float *window, int count, float tolerance_g) {
    if (count < STABILITY_WINDOW_SAMPLES) {
        return false;
    }
    float min_v = window[0];
    float max_v = window[0];
    for (int i = 1; i < count; i++) {
        if (window[i] < min_v) min_v = window[i];
        if (window[i] > max_v) max_v = window[i];
    }
    return (max_v - min_v) <= tolerance_g;
}

void weight_reader_tare(void) {
    int32_t raw = 0;
    if (hx711_read_raw(&s_hx711, &raw, HX711_READ_TIMEOUT_MS)) {
        s_tare_offset = raw;
        device_config_set_tare_offset(s_tare_offset);
        s_stability_count = 0;
        s_stability_index = 0;
        ESP_LOGI(TAG, "Tared at raw=%ld", (long)raw);
    } else {
        ESP_LOGW(TAG, "Tare failed - HX711 read timeout");
    }
}

void weight_reader_calibrate(float known_reference_weight_g) {
    if (known_reference_weight_g <= 0.0f) {
        ESP_LOGW(TAG, "Ignoring calibration with non-positive reference weight");
        return;
    }
    int32_t raw = 0;
    if (!hx711_read_raw(&s_hx711, &raw, HX711_READ_TIMEOUT_MS)) {
        ESP_LOGW(TAG, "Calibration failed - HX711 read timeout");
        return;
    }
    float new_factor = (float)(raw - s_tare_offset) / known_reference_weight_g;
    if (fabsf(new_factor) < 1e-6f) {
        ESP_LOGW(TAG, "Ignoring degenerate calibration factor");
        return;
    }
    s_calibration_factor = new_factor;
    device_config_set_calibration_factor(s_calibration_factor);
    ESP_LOGI(TAG, "Calibrated: factor=%.4f (reference=%.2fg raw=%ld)", s_calibration_factor,
             known_reference_weight_g, (long)raw);
}
