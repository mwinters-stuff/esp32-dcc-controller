#include "unity.h" // IWYU pragma: keep

extern "C" void power_settings_test_link_anchor(void);

extern "C" void app_main(void) {
  power_settings_test_link_anchor();
  UNITY_BEGIN();
  unity_run_all_tests();
  UNITY_END();
}