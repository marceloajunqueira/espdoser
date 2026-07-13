#include "config_flow.h"
#include "device_config.h"
#include "dose_cycle.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "scale_mode.h"
#include "servo_control.h"
#include "ui_common.h"
#include "ui_config_pages.h"
#include "ui_dose_screen.h"
#include "ui_scale_screen.h"
#include "weight_reader.h"

static const char *TAG = "main";

// Control task: reads weight, drives the dose_cycle state machine, and
// applies the resulting servo speed. Runs at a higher priority than the UI
// task so LVGL rendering never delays turning off the servo near the
// target weight (research.md section 8 / plan.md Constraints).
#define CONTROL_TASK_PRIORITY 10
#define CONTROL_TASK_STACK_SIZE 4096
#define CONTROL_TASK_PERIOD_MS 100 // ~HX711 10Hz sample rate

#define UI_TASK_PRIORITY 5
#define UI_TASK_STACK_SIZE 8192
#define UI_TASK_PERIOD_MS 10

static void control_task(void *arg) {
    (void)arg;
    TickType_t last_wake = xTaskGetTickCount();
    for (;;) {
        weight_reader_poll();

        int8_t speed = dose_cycle_tick(weight_reader_get_grams(), weight_reader_is_valid(),
                                        weight_reader_is_stable(), CONTROL_TASK_PERIOD_MS);
        servo_control_set_speed_percent(speed);

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(CONTROL_TASK_PERIOD_MS));
    }
}

// esp_lvgl_port already runs LVGL's own timer-handling task internally
// (configured in ui_common_init()); this task only needs to periodically
// refresh our screens' labels, guarded by ui_common_lock()/unlock() since
// esp_lvgl_port's internal task may be touching LVGL objects concurrently.
static void ui_task(void *arg) {
    (void)arg;
    for (;;) {
        if (ui_common_lock(0)) {
            if (scale_mode_is_active()) {
                ui_scale_screen_refresh();
            } else if (config_flow_is_active()) {
                ui_config_pages_refresh();
            } else {
                ui_dose_screen_refresh();
            }
            ui_common_unlock();
        }

        vTaskDelay(pdMS_TO_TICKS(UI_TASK_PERIOD_MS));
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "espdoser starting");

    device_config_load();
    weight_reader_init();
    servo_control_init();
    dose_cycle_init();
    ui_common_init();

    if (ui_common_lock(0)) {
        ui_dose_screen_init();
        ui_common_unlock();
    }

    xTaskCreate(control_task, "dose_control", CONTROL_TASK_STACK_SIZE, NULL,
                CONTROL_TASK_PRIORITY, NULL);
    xTaskCreate(ui_task, "ui", UI_TASK_STACK_SIZE, NULL, UI_TASK_PRIORITY, NULL);

    ESP_LOGI(TAG, "espdoser started");
}
