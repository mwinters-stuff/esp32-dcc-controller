#pragma once

#include "include/lvgl/lv_types.h"
#include <cstdint>
#include <functional>
#include <lvgl.h>

namespace display {

struct BottomButton {
  const char *text = nullptr;
  const char *style = "button.secondary";
  // LVGL event user data is reserved for the button's internal trampoline.
  std::function<void(lv_event_t *)> callback;
  int32_t width = 150;
};

struct BottomButtons {
  lv_obj_t *left = nullptr;
  lv_obj_t *middle = nullptr;
  lv_obj_t *right = nullptr;
};

// Empty specifications leave their corresponding position unoccupied.
BottomButtons makeBottomButtons(lv_obj_t *parent, const BottomButton &left = {}, const BottomButton &middle = {},
                                const BottomButton &right = {});

} // namespace display
