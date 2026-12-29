#include <gtest/gtest.h>

struct lv_obj_t;
#include "display/StatusBar.h"

TEST(StatusBarSignal, ConvertsAndClampsRssiToPercent) {
  EXPECT_EQ(display::wifiSignalPercent(-120), 0);
  EXPECT_EQ(display::wifiSignalPercent(-100), 0);
  EXPECT_EQ(display::wifiSignalPercent(-75), 50);
  EXPECT_EQ(display::wifiSignalPercent(-50), 100);
  EXPECT_EQ(display::wifiSignalPercent(-20), 100);
}
