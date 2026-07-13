# The pure-logic modules under test live in ../../main/ alongside main.c
# (app_main). To avoid a duplicate app_main() symbol clash with Unity's own
# test runner entry point, this test component compiles those specific
# source files directly instead of REQUIRES-ing the app's `main` component.
idf_component_register(
    SRCS
        "test_dose_cycle.c"
        "test_servo_ramp.c"
        "test_weight_stability.c"
        "test_device_config.c"
        "test_scale_mode.c"
        "test_config_flow.c"
        "../../main/device_config.c"
        "../../main/weight_reader.c"
        "../../main/servo_control.c"
        "../../main/dose_cycle.c"
        "../../main/scale_mode.c"
        "../../main/config_flow.c"
    INCLUDE_DIRS
        "."
        "../../main"
    REQUIRES
        unity
        nvs_flash
        driver
        esp_timer
        hx711
)
