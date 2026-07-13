/**
 * Unit tests for servo_control_compute_ramp_speed_percent (FR-006):
 * pure function, no hardware required.
 */
#include "unity.h"
#include "servo_control.h"

TEST_CASE("servo ramp: full speed when remaining weight is at/above threshold",
          "[servo_control]") {
    uint8_t speed = servo_control_compute_ramp_speed_percent(5.0f, 3.0f, 20, 100);
    TEST_ASSERT_EQUAL_UINT8(100, speed);
}

TEST_CASE("servo ramp: minimum speed once remaining weight reaches zero", "[servo_control]") {
    uint8_t speed = servo_control_compute_ramp_speed_percent(0.0f, 3.0f, 20, 100);
    TEST_ASSERT_EQUAL_UINT8(20, speed);
}

TEST_CASE("servo ramp: interpolates linearly between min and max inside the threshold",
          "[servo_control]") {
    // Halfway through the finishing threshold (1.5g remaining out of 3.0g)
    // should sit halfway between min (20%) and max (100%) = 60%.
    uint8_t speed = servo_control_compute_ramp_speed_percent(1.5f, 3.0f, 20, 100);
    TEST_ASSERT_UINT8_WITHIN(1, 60, speed);
}

TEST_CASE("servo ramp: never returns a speed below min or above max", "[servo_control]") {
    for (float remaining = -1.0f; remaining <= 4.0f; remaining += 0.25f) {
        uint8_t speed = servo_control_compute_ramp_speed_percent(remaining, 3.0f, 20, 100);
        TEST_ASSERT_GREATER_OR_EQUAL_UINT8(20, speed);
        TEST_ASSERT_LESS_OR_EQUAL_UINT8(100, speed);
    }
}
