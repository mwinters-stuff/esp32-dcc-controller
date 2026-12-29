/**
 * @file DisplayManager.cpp
 * @brief LVGL display driver bridge for the selected panel.
 *
 * Owns the display instance and provides LVGL's flush callback.
 */
#include "DisplayManager.h"
#include "display/P4Display.h"
#include "include/lvgl/core/lv_area.h"
#include "include/lvgl/display/lv_display.h"
#include "include/lvgl/lv_types.h"
#include <cstdint>
#include <esp_log.h>

P4Display DisplayManager::gfx;
void DisplayManager::disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *color_p) {
  gfx.flush(area, color_p);

  lv_display_flush_ready(disp);
}
