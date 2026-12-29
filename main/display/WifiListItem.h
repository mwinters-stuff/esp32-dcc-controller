#pragma once
#include "LvglWrapper.h"
#include "include/lvgl/core/lv_obj.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/font/lv_symbol_def.h"
#include "include/lvgl/lv_types.h"
#include "include/lvgl/widgets/lv_label.h"
#include <cstddef>
#include <cstdint>
#include <esp_log.h>
#include <string>
#include <utility>
namespace display {

class WifiListItem {
public:
  lv_obj_t *parentObj;
  size_t index;

  WifiListItem(lv_obj_t *parent, size_t index, std::string ssid, int8_t rssi)
      : parentObj(parent), index(index), ssid(std::move(ssid)), rssi(rssi) {
    std::string label = this->ssid + std::string(" (") + std::to_string(this->rssi) + std::string("dBm)");
    lvObj =
        makeListItemButton(parent, LV_SYMBOL_WIFI, label.c_str(),
                           LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_event_bubble(lvObj, true);
    setStylePart(lvObj, std::string("wifi.item"), LV_PART_MAIN);
    setStylePart(lvObj, std::string("wifi.item.selected"), LV_STATE_CHECKED);
    
  }

  // update RSSI and icon
  void setSignalStrength(int rssi) { this->rssi = rssi; }
  lv_obj_t *getLvObj() const { return lvObj; }
  std::string getSsid() const { return ssid; }

private:
  lv_obj_t *lvObj;
  std::string ssid;
  int8_t rssi = -100;
};
} // namespace display
