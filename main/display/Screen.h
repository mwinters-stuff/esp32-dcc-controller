#pragma once
#include "include/lvgl/display/lv_display.h"
#include "include/lvgl/lv_types.h"
#include <esp_err.h>
#include <esp_log.h>
#include <lvgl.h>
#include <memory>

namespace display {

class Screen {
public:
  virtual ~Screen() {
    if (activeScreen_ == this) {
      activeScreen_ = nullptr;
    }
  }

  // Cleans up the outgoing screen before replacing its widgets with this one's.
  virtual void showScreen(std::weak_ptr<Screen> parentScreen = std::weak_ptr<Screen>{});

protected:
  virtual void show(lv_obj_t *parent = nullptr, std::weak_ptr<Screen> parentScreen = std::weak_ptr<Screen>{}) = 0;

  virtual void cleanUp() {}

  virtual void showError(esp_err_t err) { ESP_LOGE("ERROR", "ESP Error: %s", esp_err_to_name(err)); }

  std::weak_ptr<Screen> parentScreen_;

  lv_obj_t *lvObj_ = nullptr;

private:
  inline static Screen *activeScreen_ = nullptr;
};

} // namespace display
