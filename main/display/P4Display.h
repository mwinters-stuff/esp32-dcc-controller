#pragma once

#include "driver/i2c_types.h"
#include "include/lvgl/core/lv_area.h"
#include <cstdint>
#include <driver/i2c_master.h>
#include <esp_err.h>
#include <lvgl.h>

class P4Display {
public:
  static constexpr uint32_t screenWidth = 480;
  static constexpr uint32_t screenHeight = 800;

  esp_err_t begin();
  void setBrightness(uint8_t brightness);
  bool getTouch(int32_t *x, int32_t *y);
  void flush(const lv_area_t *area, const uint8_t *pixels);

private:
  uint16_t *framebuffer_ = nullptr;
  i2c_master_dev_handle_t touch_ = nullptr;
  int32_t lastX_ = 0;
  int32_t lastY_ = 0;
  bool touching_ = false;
};
