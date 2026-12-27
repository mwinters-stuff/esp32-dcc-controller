/**
 * @file DisplayManager.cpp
 * @brief LVGL display driver bridge for the selected panel.
 *
 * Owns the display instance and provides LVGL's flush callback.
 */
#include "DisplayManager.h"
#include <esp_log.h>

P4Display DisplayManager::gfx;
void DisplayManager::disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *color_p) {
  gfx.flush(area, color_p);

  lv_display_flush_ready(disp);
}
