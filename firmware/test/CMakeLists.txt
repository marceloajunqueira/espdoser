# Unity-based host/target unit test app.
# Standalone ESP-IDF project for the Unity unit-test app (mirrors the
# `unit-test-app` convention: this is a project of its own, with its actual
# test component under test/main/). Build & run with:
#   cd firmware/test && idf.py set-target esp32c6 && idf.py build flash monitor
cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(espdoser_tests)
