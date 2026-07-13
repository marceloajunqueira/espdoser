/**
 * Unit tests for the dose_cycle state machine (FR-001 to FR-016).
 * Pure logic - no physical servo/load cell required (see dose_cycle.h: the
 * caller supplies weight/validity/stability, dose_cycle has no direct
 * hardware dependency other than servo_control_stop(), which is a no-op-safe
 * LEDC duty write even without a servo attached).
 */
#include "unity.h"
#include "device_config.h"
#include "dose_cycle.h"
#include "servo_control.h"

static void setup(void) {
    device_config_load();
    servo_control_init();
    dose_cycle_init();
}

TEST_CASE("dose_cycle happy path: IDLE -> DISPENSING -> FINISHING -> DONE", "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(10.0f);
    dose_cycle_start();
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    // Weight climbs steadily towards the target.
    dose_cycle_tick(2.0f, true, false, 100);
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    dose_cycle_tick(6.0f, true, false, 100); // remaining 4g > FINISHING_THRESHOLD (3g)
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    dose_cycle_tick(8.0f, true, false, 100); // remaining 2g <= threshold -> finishing ramp
    TEST_ASSERT_EQUAL(DOSE_STATE_FINISHING, dose_cycle_get_state());

    // Reaches target but reading not yet stable -> stays FINISHING.
    dose_cycle_tick(9.9f, true, false, 100);
    TEST_ASSERT_EQUAL(DOSE_STATE_FINISHING, dose_cycle_get_state());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.9f, dose_cycle_get_current_weight_g());

    // Reading stabilizes -> DONE, final weight registered (FR-007, FR-010).
    dose_cycle_tick(9.9f, true, true, 100);
    TEST_ASSERT_EQUAL(DOSE_STATE_DONE, dose_cycle_get_state());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 9.9f, dose_cycle_get_final_weight_g());
}

TEST_CASE("dose_cycle FR-009: Start is ignored while a dose is already active", "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(10.0f);
    dose_cycle_start();
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    dose_cycle_start(); // no-op
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());
}

TEST_CASE("dose_cycle FR-008: Start after DONE/ERROR clears state and restarts", "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(5.0f);
    dose_cycle_start();
    dose_cycle_tick(5.0f, true, true, 100); // reaches target, stable -> DONE
    TEST_ASSERT_EQUAL(DOSE_STATE_DONE, dose_cycle_get_state());

    dose_cycle_start();
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());
    TEST_ASSERT_EQUAL(DOSE_ERROR_NONE, dose_cycle_get_error_reason());
}

TEST_CASE("dose_cycle FR-012: target weight clamps to [5.0, 50.0]", "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(0.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 5.0f, dose_cycle_get_target_weight_g());

    dose_cycle_set_target_weight_g(1000.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 50.0f, dose_cycle_get_target_weight_g());

    dose_cycle_set_target_weight_g(18.5f);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 18.5f, dose_cycle_get_target_weight_g());
}

TEST_CASE("dose_cycle FR-015: target weight change ignored while dosing", "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(20.0f);
    dose_cycle_start();
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    dose_cycle_set_target_weight_g(40.0f); // must be ignored while DISPENSING
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 20.0f, dose_cycle_get_target_weight_g());
}

TEST_CASE("dose_cycle FR-013(a): stall timeout aborts after 10s without weight increase",
          "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(20.0f);
    dose_cycle_start();

    // 10 ticks of 1000ms each with no perceptible weight increase = 10s stall.
    for (int i = 0; i < 9; i++) {
        dose_cycle_tick(0.0f, true, false, 1000);
        TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());
    }
    dose_cycle_tick(0.0f, true, false, 1000); // 10th second -> timeout reached
    TEST_ASSERT_EQUAL(DOSE_STATE_ERROR, dose_cycle_get_state());
    TEST_ASSERT_EQUAL(DOSE_ERROR_STALL_TIMEOUT, dose_cycle_get_error_reason());
}

TEST_CASE("dose_cycle FR-013(b): invalid sensor reading aborts immediately", "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(20.0f);
    dose_cycle_start();

    dose_cycle_tick(3.0f, false /* invalid reading */, false, 100);
    TEST_ASSERT_EQUAL(DOSE_STATE_ERROR, dose_cycle_get_state());
    TEST_ASSERT_EQUAL(DOSE_ERROR_SENSOR_INVALID, dose_cycle_get_error_reason());
}

TEST_CASE("dose_cycle FR-016: abrupt weight drop is treated as container removed",
          "[dose_cycle]") {
    setup();
    dose_cycle_set_target_weight_g(20.0f);
    dose_cycle_start();

    dose_cycle_tick(10.0f, true, false, 100); // progressing normally
    TEST_ASSERT_EQUAL(DOSE_STATE_DISPENSING, dose_cycle_get_state());

    dose_cycle_tick(0.2f, true, false, 100); // sudden drop back near zero
    TEST_ASSERT_EQUAL(DOSE_STATE_ERROR, dose_cycle_get_state());
    TEST_ASSERT_EQUAL(DOSE_ERROR_CONTAINER_REMOVED, dose_cycle_get_error_reason());
}
