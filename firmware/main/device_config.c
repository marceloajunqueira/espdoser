#include "device_config.h"
#include <string.h>
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "device_config";
static const char *NVS_NAMESPACE = "espdoser_cfg";

static device_config_t s_config;

static void apply_defaults_and_persist(void) {
    s_config.calibration_factor = DEVICE_CONFIG_DEFAULT_CALIBRATION_FACTOR;
    s_config.tare_offset = DEVICE_CONFIG_DEFAULT_TARE_OFFSET;
    s_config.servo_min_speed_pct = DEVICE_CONFIG_DEFAULT_SERVO_MIN_SPEED_PCT;
    s_config.servo_max_speed_pct = DEVICE_CONFIG_DEFAULT_SERVO_MAX_SPEED_PCT;

    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace to persist defaults");
        return;
    }
    nvs_set_blob(handle, "cfg", &s_config, sizeof(s_config));
    nvs_commit(handle);
    nvs_close(handle);
    ESP_LOGI(TAG, "Applied and persisted default configuration");
}

void device_config_load(void) {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    // ESP_ERR_INVALID_STATE means nvs_flash_init() was already called
    // earlier (e.g. device_config_load() invoked again, such as from
    // repeated Unity test cases) - safe to ignore and continue.
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_ERROR_CHECK(err);
    }

    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        ESP_LOGI(TAG, "No prior configuration found, applying defaults");
        apply_defaults_and_persist();
        return;
    }

    size_t required_size = sizeof(s_config);
    esp_err_t read_err = nvs_get_blob(handle, "cfg", &s_config, &required_size);
    nvs_close(handle);

    if (read_err != ESP_OK || required_size != sizeof(s_config)) {
        ESP_LOGI(TAG, "Stored configuration missing/invalid, applying defaults");
        apply_defaults_and_persist();
        return;
    }

    ESP_LOGI(TAG, "Loaded configuration: cal=%.4f tare=%ld min=%u%% max=%u%%",
             s_config.calibration_factor, (long)s_config.tare_offset,
             s_config.servo_min_speed_pct, s_config.servo_max_speed_pct);
}

device_config_t device_config_get(void) {
    return s_config;
}

static void persist(void) {
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open NVS namespace to persist configuration");
        return;
    }
    nvs_set_blob(handle, "cfg", &s_config, sizeof(s_config));
    nvs_commit(handle);
    nvs_close(handle);
}

bool device_config_set_servo_speed_limits(uint8_t min_speed_pct, uint8_t max_speed_pct) {
    if (min_speed_pct < DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT) {
        ESP_LOGW(TAG, "Rejected min_speed_pct=%u (< floor %u)", min_speed_pct,
                 DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT);
        return false;
    }
    if (min_speed_pct >= max_speed_pct) {
        ESP_LOGW(TAG, "Rejected min_speed_pct=%u >= max_speed_pct=%u", min_speed_pct,
                 max_speed_pct);
        return false;
    }
    s_config.servo_min_speed_pct = min_speed_pct;
    s_config.servo_max_speed_pct = max_speed_pct;
    persist();
    return true;
}

void device_config_set_calibration_factor(float calibration_factor) {
    s_config.calibration_factor = calibration_factor;
    persist();
}

void device_config_set_tare_offset(int32_t tare_offset) {
    s_config.tare_offset = tare_offset;
    persist();
}
