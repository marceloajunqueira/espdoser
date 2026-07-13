/**
 * Unit tests for device_config_set_servo_speed_limits validation (FR-023):
 * rejects min >= max and min below the floor (DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT).
 */
#include "unity.h"
#include "device_config.h"

static void setup(void) {
    device_config_load();
}

TEST_CASE("device_config FR-023: rejects min_speed_pct below the floor", "[device_config]") {
    setup();
    device_config_t before = device_config_get();

    bool ok = device_config_set_servo_speed_limits(0, 100); // 0% < floor (5%)
    TEST_ASSERT_FALSE(ok);

    device_config_t after = device_config_get();
    TEST_ASSERT_EQUAL_UINT8(before.servo_min_speed_pct, after.servo_min_speed_pct);
    TEST_ASSERT_EQUAL_UINT8(before.servo_max_speed_pct, after.servo_max_speed_pct);
}

TEST_CASE("device_config FR-023: rejects min_speed_pct >= max_speed_pct", "[device_config]") {
    setup();
    device_config_t before = device_config_get();

    bool ok = device_config_set_servo_speed_limits(80, 50); // min > max
    TEST_ASSERT_FALSE(ok);

    device_config_t after = device_config_get();
    TEST_ASSERT_EQUAL_UINT8(before.servo_min_speed_pct, after.servo_min_speed_pct);
    TEST_ASSERT_EQUAL_UINT8(before.servo_max_speed_pct, after.servo_max_speed_pct);
}

TEST_CASE("device_config FR-023: accepts a valid min < max pair above the floor",
          "[device_config]") {
    setup();
    bool ok = device_config_set_servo_speed_limits(25, 90);
    TEST_ASSERT_TRUE(ok);

    device_config_t after = device_config_get();
    TEST_ASSERT_EQUAL_UINT8(25, after.servo_min_speed_pct);
    TEST_ASSERT_EQUAL_UINT8(90, after.servo_max_speed_pct);
}

TEST_CASE("device_config: currently loaded speed limits always satisfy FR-023 invariants",
          "[device_config]") {
    setup();
    device_config_t cfg = device_config_get();
    TEST_ASSERT_GREATER_OR_EQUAL_UINT8(DEVICE_CONFIG_SERVO_SPEED_FLOOR_PCT,
                                       cfg.servo_min_speed_pct);
    TEST_ASSERT_LESS_THAN_UINT8(cfg.servo_max_speed_pct, cfg.servo_min_speed_pct);
}

