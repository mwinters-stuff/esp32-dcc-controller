#pragma once
#include "WifiListItem.h"
#include <esp_wifi.h>
#include <memory>
#include <vector>

#include "RotaryListScreenBase.h"
#include "display/Screen.h"
#include "esp_wifi_types_generic.h"
#include "freertos/idf_additions.h"
#include "include/lvgl/core/lv_event.h"
#include "include/lvgl/lv_types.h"

namespace display {


class WifiListScreen : public RotaryListScreenBase, public std::enable_shared_from_this<WifiListScreen> {
public:
  static std::shared_ptr<WifiListScreen> instance() {
    static std::shared_ptr<WifiListScreen> s;
    if (!s)
      s.reset(new WifiListScreen());
    return s;
  }
  ~WifiListScreen() override = default;

  void show(lv_obj_t *parent = nullptr, std::weak_ptr<Screen> parentScreen = std::weak_ptr<Screen>{}) override;
  void cleanUp() override;

  // Optionally return the list object to load screen

  WifiListScreen(const WifiListScreen &) = delete;
  WifiListScreen &operator=(const WifiListScreen &) = delete;

  void button_connect_event_callback(lv_event_t *e);
  void button_back_event_callback(lv_event_t *e);
  void button_listitem_click_event_callback(lv_event_t *e);

protected:
  WifiListScreen() = default;

  static void event_connect_trampoline(lv_event_t *e) {
    auto *self = static_cast<WifiListScreen *>(lv_event_get_user_data(e));
    if (self)
      self->button_connect_event_callback(e);
  }

  static void event_back_trampoline(lv_event_t *e) {
    auto *self = static_cast<WifiListScreen *>(lv_event_get_user_data(e));
    if (self)
      self->button_back_event_callback(e);
  }

  static void event_listitem_click_trampoline(lv_event_t *e) {
    auto *self = static_cast<WifiListScreen *>(lv_event_get_user_data(e));
    if (self)
      self->button_listitem_click_event_callback(e);
  }

private:
  bool rotaryInputEnabled() const override { return !isCleanedUp; }
  void rotaryMoveFocus(int direction) override;
  void rotaryActivateFocused() override;

  void moveFocus(int direction);
  void updateFocusedState();

  int focusedIndex = -1;
  TaskHandle_t scanTaskHandle = 0;
  bool isCleanedUp = false;
  lv_obj_t *lbl_title = nullptr;
  lv_obj_t *btn_back = nullptr;
  lv_obj_t *btn_connect = nullptr;
  lv_obj_t *list_view = nullptr;
  lv_obj_t *spinner = nullptr;
  lv_obj_t *currentButton = nullptr;

  std::vector<std::shared_ptr<WifiListItem>> items;

  void scanWifiTask();
  void populateList(const std::vector<wifi_ap_record_t> &records);
  void disableButtons();
  void enableButtons();
  std::shared_ptr<WifiListItem> getCurrentCheckedItem(lv_obj_t *bn);
};

} // namespace display
