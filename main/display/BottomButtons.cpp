#include "BottomButtons.h"
#include "display/LvglWrapper.h"
#include "include/lvgl/core/lv_area.h"
#include "include/lvgl/core/lv_event.h"
#include "include/lvgl/core/lv_obj_event.h"
#include "include/lvgl/lv_types.h"
#include <cstdint>
#include <functional>
#include <memory>

namespace display {
namespace {

using ButtonCallback = std::function<void(lv_event_t *)>;
using SharedButtonCallback = std::shared_ptr<ButtonCallback>;

void buttonClicked(lv_event_t *event) {
  // A handler may delete its own button, so keep its callable alive during the call.
  auto callback = *static_cast<SharedButtonCallback *>(lv_event_get_user_data(event));
  (*callback)(event);
}

void buttonDeleted(lv_event_t *event) { delete static_cast<SharedButtonCallback *>(lv_event_get_user_data(event)); }

lv_obj_t *makeBottomButton(lv_obj_t *parent, const BottomButton &button, lv_align_t align, int32_t xOffset) {
  if (!button.text) {
    return nullptr;
  }
  lv_obj_t *obj = makeButton(parent, button.text, button.width, 40, align, xOffset, -12, button.style);
  if (button.callback) {
    auto *callback = new SharedButtonCallback(std::make_shared<ButtonCallback>(button.callback));
    lv_obj_add_event_cb(obj, buttonClicked, LV_EVENT_CLICKED, callback);
    lv_obj_add_event_cb(obj, buttonDeleted, LV_EVENT_DELETE, callback);
  }
  return obj;
}

} // namespace

BottomButtons makeBottomButtons(lv_obj_t *parent, const BottomButton &left, const BottomButton &middle,
                                const BottomButton &right) {
  return {makeBottomButton(parent, left, LV_ALIGN_BOTTOM_LEFT, 8),
          makeBottomButton(parent, middle, LV_ALIGN_BOTTOM_MID, 0),
          makeBottomButton(parent, right, LV_ALIGN_BOTTOM_RIGHT, -8)};
}

} // namespace display
