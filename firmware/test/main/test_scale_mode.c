/**
 * Unit tests for the scale_mode entry gate (FR-024): blocked while a dose
 * is DISPENSING/FINISHING.
 */
#include "unity.h"
#include "device_config.h"
#include "dose_cycle.h"
#include "scale_mode.h"
#include "servo_control.h"

static void setup(void) {
    device_config_load();
    servo_control_init();
    dose_cycle_init();
}

TEST_CASE("scale_mode FR-024: entry blocked while a dose is active", "[scale_mode]") {
    setup();
    dose_cycle_set_target_weight_g(20.0f);
    dose_cycle_start();
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    bool entered = scale_mode_enter();
    TEST_ASSERT_FALSE(entered);
    TEST_ASSERT_FALSE(scale_mode_is_active());
}

TEST_CASE("scale_mode: entry allowed while idle", "[scale_mode]") {
    setup();
    TEST_ASSERT_EQUAL(DOSE_STATE_IDLE, dose_cycle_get_state());

    bool entered = scale_mode_enter();
    TEST_ASSERT_TRUE(entered);
    TEST_ASSERT_TRUE(scale_mode_is_active());

    scale_mode_exit();
    TEST_ASSERT_FALSE(scale_mode_is_active());
}
