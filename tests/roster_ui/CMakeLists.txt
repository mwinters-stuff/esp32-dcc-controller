cmake_minimum_required(VERSION 3.16)
project(roster_ui_tests LANGUAGES C CXX)

set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../managed_components/lvgl__lvgl")
if(NOT EXISTS "${LVGL_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "LVGL is missing. Run an ESP-IDF firmware build to fetch managed components first.")
endif()

set(LV_CONF_SKIP ON CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
add_subdirectory("${LVGL_DIR}" lvgl)
target_compile_definitions(lvgl PUBLIC LV_FONT_MONTSERRAT_20=1 LV_FONT_MONTSERRAT_24=1 LV_FONT_MONTSERRAT_30=1 LV_MEM_SIZE=2097152)

add_executable(roster_ui_test
  roster_ui_test.cpp
  ../../main/display/RosterList.cpp
  ../../main/display/RotaryListScreenBase.cpp
  ../../main/display/Screen.cpp
  ../../main/display/ScreenListView.cpp
  ../../main/ui/lv_msg.cpp
)
target_compile_features(roster_ui_test PRIVATE cxx_std_17)
target_include_directories(roster_ui_test PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/fakes"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../main"
  "${LVGL_DIR}"
)
target_link_libraries(roster_ui_test PRIVATE lvgl)

enable_testing()
add_test(NAME roster_ui_test COMMAND roster_ui_test)
