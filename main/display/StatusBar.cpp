#include "StatusBar.h"

#include "connection/wifi_control.h"
#include "esp_err.h"
#include "esp_wifi_types_generic.h"
#include "include/lvgl/api_map/lv_api_map_v9_5.h"
#include "include/lvgl/core/lv_area.h"
#include "include/lvgl/core/lv_obj.h"
#include "include/lvgl/core/lv_obj_pos.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/core/lv_obj_style_gen.h"
#include "include/lvgl/core/lv_obj_tree.h"
#include "include/lvgl/core/lv_timer.h"
#include "include/lvgl/display/lv_display.h"
#include "include/lvgl/draw/lv_color.h"
#include "include/lvgl/font/lv_symbol_def.h"
#include "include/lvgl/lv_types.h"
#include "include/lvgl/widgets/lv_label.h"
#include <cstdint>
#include <esp_log.h>
#include <esp_wifi.h>
#include <string>

namespace display {
namespace {
constexpr int kBarHeight = 28;
constexpr uint32_t kRefreshMs = 2000;
constexpr char kTag[] = "STATUS_BAR";
lv_obj_t *content = nullptr;
lv_obj_t *dccLabel = nullptr;
lv_obj_t *wifiLabel = nullptr;
lv_obj_t *signalBars[4] = {};
lv_timer_t *refreshTimer = nullptr;
std::string dccServer;

void refreshStatus(lv_timer_t *) {
  auto state = utilities::WifiControl::instance()->connectionState();
  if (state == utilities::WifiControl::CONNECTED) {
    std::string text = "DCC: " + (dccServer.empty() ? std::string("connected") : dccServer);
    lv_label_set_text(dccLabel, text.c_str());
  } else if (state == utilities::WifiControl::CONNECTING) {
    lv_label_set_text(dccLabel, "DCC: connecting");
  } else {
    lv_label_set_text(dccLabel, "DCC: disconnected");
  }

  wifi_ap_record_t ap = {};
  const esp_err_t err = esp_wifi_sta_get_ap_info(&ap);
  const bool connected = err == ESP_OK;
  static esp_err_t lastError = ESP_OK;
  if (connected) {
    lv_label_set_text_fmt(wifiLabel, LV_SYMBOL_WIFI " %d%%", wifiSignalPercent(ap.rssi));
  } else {
    lv_label_set_text(wifiLabel, LV_SYMBOL_WIFI " --");
    if (err != ESP_ERR_WIFI_NOT_INIT && err != ESP_ERR_WIFI_NOT_STARTED && err != ESP_ERR_WIFI_NOT_CONNECT) {
      if (err != lastError) {
        ESP_LOGW(kTag, "Cannot read Wi-Fi signal: %s", esp_err_to_name(err));
      }
    }
  }
  lastError = err;

  const int percent = connected ? wifiSignalPercent(ap.rssi) : 0;
  const int activeBars = connected ? (percent == 0 ? 1 : (percent + 24) / 25) : 0;
  for (int i = 0; i < 4; ++i) {
    lv_obj_set_style_bg_color(signalBars[i], lv_color_hex(i < activeBars ? 0x54C878 : 0x5C6670), 0);
  }
}
} // namespace

lv_obj_t *statusBarContent() {
  lv_obj_t *screen = lv_screen_active();
  if (content != nullptr && lv_obj_is_valid(content) && lv_obj_get_parent(content) == screen) {
    return content;
  }

  const int width = lv_display_get_horizontal_resolution(nullptr);
  const int height = lv_display_get_vertical_resolution(nullptr);
  content = lv_obj_create(screen);
  lv_obj_remove_style_all(content);
  lv_obj_set_size(content, width, height - kBarHeight);
  lv_obj_align(content, LV_ALIGN_TOP_LEFT, 0, kBarHeight);
  lv_obj_set_scrollable(content, false);

  lv_obj_t *bar = lv_obj_create(screen);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, width, kBarHeight);
  lv_obj_set_style_bg_color(bar, lv_color_hex(0x26323C), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(bar, false);
  lv_obj_set_clickable(bar, false);

  dccLabel = lv_label_create(bar);
  lv_obj_set_width(dccLabel, width - 125);
  lv_label_set_long_mode(dccLabel, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_color(dccLabel, lv_color_white(), 0);
  lv_obj_align(dccLabel, LV_ALIGN_LEFT_MID, 8, 0);

  wifiLabel = lv_label_create(bar);
  lv_obj_set_style_text_color(wifiLabel, lv_color_white(), 0);
  lv_obj_align(wifiLabel, LV_ALIGN_RIGHT_MID, -8, 0);

  for (int i = 0; i < 4; ++i) {
    signalBars[i] = lv_obj_create(bar);
    lv_obj_remove_style_all(signalBars[i]);
    lv_obj_set_size(signalBars[i], 3, 4 + i * 3);
    lv_obj_align(signalBars[i], LV_ALIGN_RIGHT_MID, -105 + i * 5, (9 - i * 3) / 2);
    lv_obj_set_style_bg_opa(signalBars[i], LV_OPA_COVER, 0);
    lv_obj_set_clickable(signalBars[i], false);
  }
  refreshStatus(nullptr);
  if (refreshTimer == nullptr) {
    refreshTimer = lv_timer_create(refreshStatus, kRefreshMs, nullptr);
    if (refreshTimer == nullptr) {
      ESP_LOGE(kTag, "Failed to create status refresh timer");
    }
  }
  return content;
}

void setStatusBarDccServer(const std::string &name) { dccServer = name; }

} // namespace display
