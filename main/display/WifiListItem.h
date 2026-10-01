#pragma once
#include "LvglWrapper.h"
#include <esp_log.h>
#include <lvgl.h>
#include <string>
namespace display {

class WifiListItem {
public:
  lv_obj_t *parentObj;
  size_t index;

  WifiListItem(lv_obj_t *parent, size_t index, std::string ssid, int8_t rssi)
      : parentObj(parent), index(index), ssid(std::move(ssid)), rssi(rssi) {
    lvObj =
        makeListItemButton(parent, LV_SYMBOL_WIFI, (this->ssid + " (" + std::to_string(this->rssi) + "dBm)").c_str(),
                           LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_event_bubble(lvObj, true);
    setStylePart(lvObj, "wifi.item", LV_PART_MAIN);
    setStylePart(lvObj, "wifi.item.selected", LV_STATE_CHECKED);
    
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
