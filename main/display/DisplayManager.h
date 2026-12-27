#pragma once

#include "P4Display.h"
#include <lvgl.h>

class DisplayManager {
public:
  static uint16_t bufferSize() { return gfx.screenWidth * gfx.screenHeight / 10; };

  static P4Display gfx;
  static void disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *color_p);
};
