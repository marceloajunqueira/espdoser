/**
 * Unit tests for weight_reader_stability_check (FR-007): pure helper, no
 * physical HX711 required.
 */
#include "unity.h"
#include "weight_reader.h"

TEST_CASE("weight stability: unstable when window not yet full", "[weight_reader]") {
    float window[5] = {10.0f, 10.0f, 10.0f};
    TEST_ASSERT_FALSE(weight_reader_stability_check(window, 3, 0.1f));
}

TEST_CASE("weight stability: stable when all samples are within tolerance", "[weight_reader]") {
    float window[5] = {10.00f, 10.02f, 9.98f, 10.01f, 9.99f};
    TEST_ASSERT_TRUE(weight_reader_stability_check(window, 5, 0.1f));
}

TEST_CASE("weight stability: unstable when a sample exceeds tolerance", "[weight_reader]") {
    float window[5] = {10.0f, 10.0f, 10.5f, 10.0f, 10.0f};
    TEST_ASSERT_FALSE(weight_reader_stability_check(window, 5, 0.1f));
}
