cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
if(NOT IDF_TARGET STREQUAL "esp32p4")
  message(FATAL_ERROR "This test app only supports ESP32-P4 (selected: ${IDF_TARGET}).")
endif()
idf_build_set_property(MINIMAL_BUILD ON)
project(power_settings_unity_tests)