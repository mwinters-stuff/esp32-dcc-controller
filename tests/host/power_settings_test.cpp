#include "definitions.h"
#include "nvs_handle.hpp"
#include "utilities/PowerSettings.h"

#include <gtest/gtest.h>

using utilities::PowerSettings;

static void check_settings(const PowerSettings &settings, uint16_t display, uint16_t sleep) {
  EXPECT_EQ(settings.displayOffMinutes, display);
  EXPECT_EQ(settings.sleepDisconnectMinutes, sleep);
}

TEST(PowerSettings, Defaults) { check_settings(utilities::defaultPowerSettings(), 2, 5); }

TEST(PowerSettings, NormalizationClampsAndOrdersValues) {
  struct Case {
    PowerSettings input;
    PowerSettings expected;
  };
  const Case cases[] = {
      {{0, 0}, {1, 2}},
      {{1, 2}, {1, 2}},
      {{12, 12}, {12, 13}},
      {{15, 3}, {15, 16}},
      {{239, 240}, {239, 240}},
      {{240, 240}, {239, 240}},
      {{UINT16_MAX, UINT16_MAX}, {239, 240}},
      {{1, UINT16_MAX}, {1, 240}},
  };
  for (const auto &test : cases) {
    SCOPED_TRACE(::testing::Message() << "input: " << test.input.displayOffMinutes << ", "
                                      << test.input.sleepDisconnectMinutes);
    auto settings = test.input;
    utilities::normalizePowerSettings(settings);
    check_settings(settings, test.expected.displayOffMinutes, test.expected.sleepDisconnectMinutes);
    utilities::normalizePowerSettings(settings);
    check_settings(settings, test.expected.displayOffMinutes, test.expected.sleepDisconnectMinutes);
  }
}

class PowerSettingsStorageTest : public ::testing::Test {
protected:
  void SetUp() override { fake_nvs::reset(); }
};

TEST_F(PowerSettingsStorageTest, LoadsDefaultsAndNormalizesStoredValues) {
  check_settings(utilities::loadPowerSettings(), 2, 5);
  EXPECT_EQ(fake_nvs::opened_namespace, NVS_NAMESPACE_SETTINGS);
  EXPECT_EQ(fake_nvs::opened_mode, NVS_READONLY);
  fake_nvs::values[NVS_DISPLAY_OFF_MINUTES] = 8;
  check_settings(utilities::loadPowerSettings(), 8, 9);
  fake_nvs::values[NVS_SLEEP_DISCONNECT_MINUTES] = 0;
  check_settings(utilities::loadPowerSettings(), 8, 9);
  fake_nvs::open_error = ESP_FAIL;
  check_settings(utilities::loadPowerSettings(), 2, 5);
}

TEST_F(PowerSettingsStorageTest, SavesNormalizedValuesAndLoadsThemAgain) {
  const PowerSettings input{12, 12};
  EXPECT_EQ(utilities::savePowerSettings(input), ESP_OK);
  EXPECT_EQ(fake_nvs::opened_namespace, NVS_NAMESPACE_SETTINGS);
  EXPECT_EQ(fake_nvs::opened_mode, NVS_READWRITE);
  check_settings(input, 12, 12);
  EXPECT_EQ(fake_nvs::values.at(NVS_DISPLAY_OFF_MINUTES), 12);
  EXPECT_EQ(fake_nvs::values.at(NVS_SLEEP_DISCONNECT_MINUTES), 13);
  check_settings(utilities::loadPowerSettings(), 12, 13);
}

TEST_F(PowerSettingsStorageTest, ReportsOpenErrorWithoutWriting) {
  fake_nvs::open_error = ESP_FAIL;
  EXPECT_EQ(utilities::savePowerSettings({20, 30}), ESP_FAIL);
  EXPECT_EQ(fake_nvs::set_calls, 0);
  EXPECT_EQ(fake_nvs::commit_calls, 0);
}

TEST_F(PowerSettingsStorageTest, ReportsFirstWriteErrorWithoutContinuing) {
  fake_nvs::set_error = ESP_FAIL;
  fake_nvs::failing_key = NVS_DISPLAY_OFF_MINUTES;
  EXPECT_EQ(utilities::savePowerSettings({20, 30}), ESP_FAIL);
  EXPECT_EQ(fake_nvs::set_calls, 1);
  EXPECT_EQ(fake_nvs::commit_calls, 0);
}

TEST_F(PowerSettingsStorageTest, ReportsSecondWriteErrorWithoutCommitting) {
  fake_nvs::set_error = ESP_FAIL;
  fake_nvs::failing_key = NVS_SLEEP_DISCONNECT_MINUTES;
  EXPECT_EQ(utilities::savePowerSettings({20, 30}), ESP_FAIL);
  EXPECT_EQ(fake_nvs::set_calls, 2);
  EXPECT_EQ(fake_nvs::commit_calls, 0);
}

TEST_F(PowerSettingsStorageTest, ReportsCommitError) {
  fake_nvs::commit_error = ESP_FAIL;
  EXPECT_EQ(utilities::savePowerSettings({20, 30}), ESP_FAIL);
  EXPECT_EQ(fake_nvs::commit_calls, 1);
}
