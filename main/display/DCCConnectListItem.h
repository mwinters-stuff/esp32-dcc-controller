#pragma once
#include "LvglWrapper.h"
#include "include/lvgl/core/lv_obj.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/font/lv_symbol_def.h"
#include "include/lvgl/lv_types.h"
#include "include/lvgl/widgets/lv_label.h"
#include "utilities/WifiHandler.h"
#include <cstddef>
#include <esp_log.h>
#include <lvgl.h>
#include <memory>
#include <string>

namespace display {

class DCCConnectListItem {
public:
  static std::shared_ptr<DCCConnectListItem> currentListItem;

  DCCConnectListItem(lv_obj_t *parent, size_t index, utilities::WithrottleDevice device, bool isSaved = false)
      : device_(device) {
    const char *icon = isSaved ? LV_SYMBOL_SAVE : LV_SYMBOL_WIFI;
    lvObj = makeListItemButton(parent, icon,
                               (device.instance + " (" + device.ip + ":" + std::to_string(device.port) + ")").c_str(),
                               LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_event_bubble(lvObj, true);
    setStylePart(lvObj, "wifi.item", LV_PART_MAIN);
    setStylePart(lvObj, "wifi.item.selected", LV_STATE_CHECKED);
  }

  lv_obj_t *getLvObj() const { return lvObj; }

  bool matches(const utilities::WithrottleDevice &other) const {
    // Endpoint identity is IP+port; instance/hostname can legitimately differ
    // between saved and mDNS-discovered records.
    return device_.ip == other.ip && device_.port == other.port;
  }

  bool isSame(const utilities::WithrottleDevice &other) const {
    return device_.instance == other.instance && device_.hostname == other.hostname && device_.ip == other.ip &&
           device_.port == other.port;
  }

  void update(const utilities::WithrottleDevice &other) {
    device_.instance = other.instance;
    device_.hostname = other.hostname;
    device_.ip = other.ip;
    device_.port = other.port;
    device_.txt = other.txt;

    // Update displayed text
    std::string itemText = getText();
    listItemSetText(lvObj, itemText.c_str());
  }

  std::string getText() const {
    const std::string &name = !device_.instance.empty()   ? device_.instance
                              : !device_.hostname.empty() ? device_.hostname
                                                          : device_.ip;
    return name + " (" + device_.ip + ":" + std::to_string(device_.port) + ")";
  }

  const utilities::WithrottleDevice &device() const { return device_; }

private:
  lv_obj_t *lvObj;
  utilities::WithrottleDevice device_;
};
} // namespace display
