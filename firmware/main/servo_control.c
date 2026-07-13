#include "servo_control.h"
#include "driver/ledc.h"
#include "esp_log.h"

static const char *TAG = "servo_control";

// GPIO wired to the continuous-rotation servo signal line. GPIO1/2/3 (SPI),
// GPIO14/15/22/23 (LCD), GPIO18/19 (I2C/touch) and GPIO20/21 (touch RST/INT)
// are confirmed used by the display/touch BSP (research.md section 2) -
// GPIO10 below is a free candidate but NOT yet confirmed against the
// official schematic (ESP32-C6-Touch-LCD-1.47-Schematic.pdf).
#define SERVO_PWM_GPIO 10

// Uses LEDC_TIMER_1/LEDC_CHANNEL_1 (NOT timer/channel 0) because the
// display backlight PWM in the vendored BSP (components/esp_bsp/bsp_display.c)
// already occupies LEDC_TIMER_0/LEDC_CHANNEL_0 on LEDC_LOW_SPEED_MODE.
#define SERVO_LEDC_TIMER LEDC_TIMER_1
#define SERVO_LEDC_MODE LEDC_LOW_SPEED_MODE
#define SERVO_LEDC_CHANNEL LEDC_CHANNEL_1
#define SERVO_PWM_FREQ_HZ 50 // standard RC servo pulse train

// LEDC duty resolution: 16-bit gives fine-grained pulse width control at 50Hz.
#define SERVO_LEDC_DUTY_RESOLUTION LEDC_TIMER_16_BIT
#define SERVO_LEDC_MAX_DUTY ((1 << 16) - 1)

// Standard RC pulse widths, in microseconds:
//   1500us = stopped, 1000us = full speed one direction,
//   2000us = full speed the other direction.
#define SERVO_PULSE_STOP_US 1500
#define SERVO_PULSE_MIN_US 1000
#define SERVO_PULSE_MAX_US 2000
#define SERVO_PERIOD_US (1000000 / SERVO_PWM_FREQ_HZ)

void servo_control_init(void) {
    ledc_timer_config_t timer_cfg = {
        .speed_mode = SERVO_LEDC_MODE,
        .timer_num = SERVO_LEDC_TIMER,
        .duty_resolution = SERVO_LEDC_DUTY_RESOLUTION,
        .freq_hz = SERVO_PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_timer_config(&timer_cfg);

    ledc_channel_config_t channel_cfg = {
        .gpio_num = SERVO_PWM_GPIO,
        .speed_mode = SERVO_LEDC_MODE,
        .channel = SERVO_LEDC_CHANNEL,
        .timer_sel = SERVO_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ledc_channel_config(&channel_cfg);

    servo_control_stop();
    ESP_LOGI(TAG, "servo_control initialized (GPIO%d, %dHz)", SERVO_PWM_GPIO, SERVO_PWM_FREQ_HZ);
}

static void set_pulse_width_us(uint32_t pulse_us) {
    uint32_t duty = (uint32_t)(((uint64_t)pulse_us * SERVO_LEDC_MAX_DUTY) / SERVO_PERIOD_US);
    ledc_set_duty(SERVO_LEDC_MODE, SERVO_LEDC_CHANNEL, duty);
    ledc_update_duty(SERVO_LEDC_MODE, SERVO_LEDC_CHANNEL);
}

void servo_control_set_speed_percent(int8_t signed_speed_percent) {
    if (signed_speed_percent == 0) {
        servo_control_stop();
        return;
    }

    int magnitude = signed_speed_percent > 0 ? signed_speed_percent : -signed_speed_percent;
    if (magnitude > 100) magnitude = 100;

    uint32_t pulse_us;
    if (signed_speed_percent > 0) {
        // Stop -> Max in the "positive" direction.
        pulse_us =
            SERVO_PULSE_STOP_US +
            ((SERVO_PULSE_MAX_US - SERVO_PULSE_STOP_US) * (uint32_t)magnitude) / 100;
    } else {
        // Stop -> Max in the "negative" direction.
        pulse_us =
            SERVO_PULSE_STOP_US -
            ((SERVO_PULSE_STOP_US - SERVO_PULSE_MIN_US) * (uint32_t)magnitude) / 100;
    }
    set_pulse_width_us(pulse_us);
}

void servo_control_stop(void) {
    set_pulse_width_us(SERVO_PULSE_STOP_US);
}

uint8_t servo_control_compute_ramp_speed_percent(float remaining_weight_g,
                                                  float finishing_threshold_g,
                                                  uint8_t min_speed_pct, uint8_t max_speed_pct) {
    if (remaining_weight_g <= 0.0f) {
        return min_speed_pct;
    }
    if (remaining_weight_g >= finishing_threshold_g || finishing_threshold_g <= 0.0f) {
        return max_speed_pct;
    }

    // Linear ramp: speed scales from max_speed_pct (at the threshold) down
    // to min_speed_pct (as remaining_weight_g approaches 0), giving a
    // smooth "slow finish" (FR-006).
    float ratio = remaining_weight_g / finishing_threshold_g; // 0..1
    float speed = (float)min_speed_pct + ratio * (float)(max_speed_pct - min_speed_pct);

    if (speed < (float)min_speed_pct) speed = (float)min_speed_pct;
    if (speed > (float)max_speed_pct) speed = (float)max_speed_pct;
    return (uint8_t)(speed + 0.5f);
}
