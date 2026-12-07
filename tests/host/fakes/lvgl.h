#pragma once

using lv_async_cb_t = void (*)(void *);
enum lv_result_t { LV_RESULT_INVALID, LV_RESULT_OK };

namespace fake_lvgl {
inline int lock_depth = 0;
inline bool called_while_locked = false;
inline lv_result_t result = LV_RESULT_OK;
inline lv_async_cb_t callback = nullptr;
inline void *callback_data = nullptr;
} // namespace fake_lvgl

inline void lv_lock() { ++fake_lvgl::lock_depth; }
inline void lv_unlock() { --fake_lvgl::lock_depth; }
inline lv_result_t lv_async_call(lv_async_cb_t callback, void *data) {
  fake_lvgl::called_while_locked = fake_lvgl::lock_depth > 0;
  if (fake_lvgl::result == LV_RESULT_OK) {
    fake_lvgl::callback = callback;
    fake_lvgl::callback_data = data;
  }
  return fake_lvgl::result;
}
