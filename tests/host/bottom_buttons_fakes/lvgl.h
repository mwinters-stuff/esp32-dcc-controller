#pragma once

#include <cstdint>

struct lv_event_t;
using lv_event_cb_t = void (*)(lv_event_t *);
enum lv_align_t { LV_ALIGN_BOTTOM_LEFT, LV_ALIGN_BOTTOM_MID, LV_ALIGN_BOTTOM_RIGHT };
enum lv_event_code_t { LV_EVENT_CLICKED, LV_EVENT_DELETE };
struct lv_font_t {};
struct lv_obj_t {
  int32_t x = 0;
  int32_t y = 0;
  int32_t width = 0;
  int32_t height = 0;
};

void lv_obj_add_event_cb(lv_obj_t *obj, lv_event_cb_t callback, lv_event_code_t code, void *userData);
void *lv_event_get_user_data(lv_event_t *event);
void lv_obj_update_layout(lv_obj_t *obj);
int32_t lv_obj_get_y(const lv_obj_t *obj);
int32_t lv_obj_get_width(const lv_obj_t *obj);
int32_t lv_obj_get_height(const lv_obj_t *obj);
