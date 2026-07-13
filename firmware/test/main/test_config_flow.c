/**
 * Unit tests for config_flow: page sequencing, discarding unconfirmed
 * changes on cancel (FR-025), and the entry gate while a dose is active
 * (FR-024, mirrors test_scale_mode.c).
 */
#include "unity.h"
#include "config_flow.h"
#include "device_config.h"
#include "dose_cycle.h"
#include "servo_control.h"

static void setup(void) {
    device_config_load();
    servo_control_init();
    dose_cycle_init();
}

TEST_CASE("config_flow FR-024: entry blocked while a dose is active", "[config_flow]") {
    setup();
    dose_cycle_set_target_weight_g(20.0f);
    dose_cycle_start();

    bool entered = config_flow_enter();
    TEST_ASSERT_FALSE(entered);
    TEST_ASSERT_FALSE(config_flow_is_active());
}

TEST_CASE("config_flow: page sequence advances min -> max -> calibration -> done",
          "[config_flow]") {
    setup();
    TEST_ASSERT_TRUE(config_flow_enter());
    TEST_ASSERT_EQUAL(CONFIG_PAGE_MIN_SPEED, config_flow_get_current_page());

    TEST_ASSERT_TRUE(config_flow_confirm_current_page());
    TEST_ASSERT_EQUAL(CONFIG_PAGE_MAX_SPEED, config_flow_get_current_page());

    TEST_ASSERT_TRUE(config_flow_confirm_current_page());
    TEST_ASSERT_EQUAL(CONFIG_PAGE_CALIBRATION, config_flow_get_current_page());

    TEST_ASSERT_TRUE(config_flow_confirm_current_page());
    TEST_ASSERT_FALSE(config_flow_is_active()); // flow complete (FR-020)
}

TEST_CASE("config_flow FR-025: cancel discards pending (unconfirmed) changes",
          "[config_flow]") {
    setup();
    device_config_t before = device_config_get();

    TEST_ASSERT_TRUE(config_flow_enter());
    config_flow_adjust_current_page(15.0f); // change pending min speed, not yet confirmed
    config_flow_cancel();

    device_config_t after = device_config_get();
    TEST_ASSERT_EQUAL_UINT8(before.servo_min_speed_pct, after.servo_min_speed_pct);
    TEST_ASSERT_EQUAL_UINT8(before.servo_max_speed_pct, after.servo_max_speed_pct);
    TEST_ASSERT_FALSE(config_flow_is_active());
}
