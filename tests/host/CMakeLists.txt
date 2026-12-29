cmake_minimum_required(VERSION 3.16)
project(controller_host_tests LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

enable_testing()
find_package(Threads REQUIRED)
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://codeload.github.com/google/googletest/tar.gz/6910c9d9165801d8827d628cb72eb7ea9dd538c5
  URL_HASH SHA256=bde221be7f3841fcbc3971665d77d717116394a42155d988ee6407dfc39f1f09
)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

function(add_host_test name)
  add_executable(${name} ${ARGN})
  target_compile_features(${name} PRIVATE cxx_std_17)
  target_include_directories(${name} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fakes"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../main"
  )
  target_link_libraries(${name} PRIVATE GTest::gmock_main Threads::Threads)
  gtest_discover_tests(${name})
endfunction()

add_host_test(power_settings_test
  power_settings_test.cpp
  ../../main/utilities/PowerSettings.cpp
)
add_host_test(lv_msg_test
  lv_msg_test.cpp
  ../../main/ui/lv_msg.cpp
)
add_host_test(tcp_stream_test
  tcp_stream_test.cpp
  ../../main/connection/wifi_connection.cpp
)
add_host_test(dcc_delegate_test
  dcc_delegate_test.cpp
  ../../main/connection/dcc_delegate.cpp
  ../../main/ui/lv_msg.cpp
)
add_host_test(status_bar_test
  status_bar_test.cpp
)
add_host_test(bottom_buttons_test
  bottom_buttons_test.cpp
  ../../main/display/BottomButtons.cpp
)
target_include_directories(bottom_buttons_test BEFORE PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/bottom_buttons_fakes"
)
add_host_test(screen_list_view_test
  screen_list_view_test.cpp
  ../../main/display/ScreenListView.cpp
)
target_include_directories(screen_list_view_test BEFORE PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/bottom_buttons_fakes"
)
