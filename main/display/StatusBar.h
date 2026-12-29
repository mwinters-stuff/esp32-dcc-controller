#pragma once

#include "include/lvgl/lv_types.h"
#include <lvgl.h>
#include <string>

namespace display {

lv_obj_t *statusBarContent();
void setStatusBarDccServer(const std::string &name);

// Approximate signal quality using the common -100 to -50 dBm range.
constexpr int wifiSignalPercent(int rssi) { return rssi <= -100 ? 0 : rssi >= -50 ? 100 : (rssi + 100) * 2; }

} // namespace display
