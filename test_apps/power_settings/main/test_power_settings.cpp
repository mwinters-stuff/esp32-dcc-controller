#include "PowerSettings.h"

#include <nvs_flash.h>
#include <unity.h>

using utilities::PowerSettings;

extern "C" void power_settings_test_link_anchor(void) {}

TEST_CASE("Power settings defaults are correct", "[PowerSettings]") {
  const PowerSettings settings = utilities::defaultPowerSettings();

  TEST_ASSERT_EQUAL_UINT16(2, settings.displayOffMinutes);
  TEST_ASSERT_EQUAL_UINT16(5, settings.sleepDisconnectMinutes);
}

TEST_CASE("Power settings normalization clamps and orders values", "[PowerSettings]") {
  PowerSettings settings{0, 0};
  utilities::normalizePowerSettings(settings);
  TEST_ASSERT_EQUAL_UINT16(1, settings.displayOffMinutes);
  TEST_ASSERT_EQUAL_UINT16(2, settings.sleepDisconnectMinutes);

  settings = PowerSettings{250, 250};
  utilities::normalizePowerSettings(settings);
  TEST_ASSERT_EQUAL_UINT16(239, settings.displayOffMinutes);
  TEST_ASSERT_EQUAL_UINT16(240, settings.sleepDisconnectMinutes);

  settings = PowerSettings{12, 12};
  utilities::normalizePowerSettings(settings);
  TEST_ASSERT_EQUAL_UINT16(12, settings.displayOffMinutes);
  TEST_ASSERT_EQUAL_UINT16(13, settings.sleepDisconnectMinutes);
}

TEST_CASE("Power settings load defaults and round-trip through NVS", "[PowerSettings]") {
  ESP_ERROR_CHECK(nvs_flash_erase());
  ESP_ERROR_CHECK(nvs_flash_init());

  PowerSettings settings = utilities::loadPowerSettings();
  TEST_ASSERT_EQUAL_UINT16(2, settings.displayOffMinutes);
  TEST_ASSERT_EQUAL_UINT16(5, settings.sleepDisconnectMinutes);

  const PowerSettings input{12, 12};
  TEST_ASSERT_EQUAL(ESP_OK, utilities::savePowerSettings(input));

  settings = utilities::loadPowerSettings();
  TEST_ASSERT_EQUAL_UINT16(12, settings.displayOffMinutes);
  TEST_ASSERT_EQUAL_UINT16(13, settings.sleepDisconnectMinutes);
}