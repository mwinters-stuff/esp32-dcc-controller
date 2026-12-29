#pragma once

#include <lvgl.h>
#include <string>

namespace display {
lv_obj_t *makeButton(lv_obj_t *parent, const char *text, int32_t width, int32_t height, lv_align_t align,
                     int32_t xOffset, int32_t yOffset, const std::string &style, const lv_font_t *font = nullptr);
lv_obj_t *makeListView(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height,
                       const std::string &style = std::string());
lv_obj_t *makeScreenListView(lv_obj_t *parent, lv_obj_t *title, lv_obj_t *bottomAnchor);
} // namespace display
