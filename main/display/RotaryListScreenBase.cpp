#include "RotaryListScreenBase.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/core/lv_obj_style_gen.h"
#include "include/lvgl/core/lv_style.h"
#include "include/lvgl/draw/lv_color.h"
#include "include/lvgl/lv_types.h"
#include "utilities/RotaryEncoder.h"
#include <atomic>
#include <cstdint>
#include <lvgl.h>
#include "ui/lv_msg.h"

namespace display {

void RotaryListScreenBase::applyFocusOutline(lv_obj_t *obj, bool focused) {
  if (!obj) {
    return;
  }
  lv_obj_set_style_border_width(obj, focused ? 2 : 0, LV_PART_MAIN);
  lv_obj_set_style_border_opa(obj, focused ? LV_OPA_100 : LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_color(obj, lv_color_hex(0xFF6B00), LV_PART_MAIN);
  lv_obj_set_style_border_side(obj, focused ? LV_BORDER_SIDE_FULL : LV_BORDER_SIDE_NONE, LV_PART_MAIN);
}

void RotaryListScreenBase::rotaryAttach() {
  pendingRotateSteps_.store(0, std::memory_order_relaxed);
  rotateProcessQueued_.store(false, std::memory_order_relaxed);
  utilities::RotaryEncoder::instance()->setCallbacks(
      &RotaryListScreenBase::rotary_rotate_trampoline, &RotaryListScreenBase::rotary_click_trampoline,
      &RotaryListScreenBase::rotary_long_press_trampoline, this, &RotaryListScreenBase::rotary_double_click_trampoline);
}

void RotaryListScreenBase::rotaryDetach() {
  pendingRotateSteps_.store(0, std::memory_order_relaxed);
  rotateProcessQueued_.store(false, std::memory_order_relaxed);
  utilities::RotaryEncoder::instance()->clearCallbacks(this);
}

void RotaryListScreenBase::rotaryNavigateBack() {
  if (!rotaryInputEnabled()) {
    return;
  }
  if (auto screen = parentScreen_.lock()) {
    cleanUp();
    screen->showScreen();
  }
}

void RotaryListScreenBase::rotaryHandleLongPress() { rotaryNavigateBack(); }

void RotaryListScreenBase::rotaryHandleDoubleClick() {}

void RotaryListScreenBase::processPendingRotate() {
  rotateProcessQueued_.store(false, std::memory_order_relaxed);

  if (!rotaryInputEnabled()) {
    pendingRotateSteps_.store(0, std::memory_order_relaxed);
    return;
  }

  int32_t steps = pendingRotateSteps_.exchange(0, std::memory_order_relaxed);
  constexpr int32_t kMaxStepsPerDispatch = 16;
  if (steps > kMaxStepsPerDispatch) {
    pendingRotateSteps_.fetch_add(steps - kMaxStepsPerDispatch, std::memory_order_relaxed);
    steps = kMaxStepsPerDispatch;
  } else if (steps < -kMaxStepsPerDispatch) {
    pendingRotateSteps_.fetch_add(steps + kMaxStepsPerDispatch, std::memory_order_relaxed);
    steps = -kMaxStepsPerDispatch;
  }

  while (steps > 0) {
    rotaryMoveFocus(1);
    --steps;
  }
  while (steps < 0) {
    rotaryMoveFocus(-1);
    ++steps;
  }

  if (pendingRotateSteps_.load(std::memory_order_relaxed) != 0 && !rotateProcessQueued_.exchange(true)) {
    if (lv_async_call_safe(&RotaryListScreenBase::rotary_process_trampoline, this) != LV_RESULT_OK) {
      rotateProcessQueued_.store(false, std::memory_order_relaxed);
    }
  }
}

void RotaryListScreenBase::rotary_rotate_trampoline(int32_t delta, void *userData) {
  auto *self = static_cast<RotaryListScreenBase *>(userData);
  if (!self || !self->rotaryInputEnabled()) {
    return;
  }

  self->pendingRotateSteps_.fetch_add(delta, std::memory_order_relaxed);
  if (!self->rotateProcessQueued_.exchange(true)) {
    if (lv_async_call_safe(&RotaryListScreenBase::rotary_process_trampoline, self) != LV_RESULT_OK) {
      self->rotateProcessQueued_.store(false, std::memory_order_relaxed);
    }
  }
}

void RotaryListScreenBase::rotary_click_trampoline(void *userData) {
  auto *self = static_cast<RotaryListScreenBase *>(userData);
  if (!self || !self->rotaryInputEnabled()) {
    return;
  }

  lv_async_call_safe(
      [](void *ctx) {
        auto *screen = static_cast<RotaryListScreenBase *>(ctx);
        if (screen && screen->rotaryInputEnabled()) {
          screen->rotaryActivateFocused();
        }
      },
      self);
}

void RotaryListScreenBase::rotary_double_click_trampoline(void *userData) {
  auto *self = static_cast<RotaryListScreenBase *>(userData);
  if (!self || !self->rotaryInputEnabled()) {
    return;
  }

  lv_async_call_safe(
      [](void *ctx) {
        auto *screen = static_cast<RotaryListScreenBase *>(ctx);
        if (screen && screen->rotaryInputEnabled()) {
          screen->rotaryHandleDoubleClick();
        }
      },
      self);
}

void RotaryListScreenBase::rotary_long_press_trampoline(void *userData) {
  auto *self = static_cast<RotaryListScreenBase *>(userData);
  if (!self || !self->rotaryInputEnabled()) {
    return;
  }

  lv_async_call_safe(
      [](void *ctx) {
        auto *screen = static_cast<RotaryListScreenBase *>(ctx);
        if (screen && screen->rotaryInputEnabled()) {
          screen->rotaryHandleLongPress();
        }
      },
      self);
}

void RotaryListScreenBase::rotary_process_trampoline(void *userData) {
  auto *self = static_cast<RotaryListScreenBase *>(userData);
  if (self) {
    self->processPendingRotate();
  }
}

} // namespace display