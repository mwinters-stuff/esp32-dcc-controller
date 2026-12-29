#include "display/LvglWrapper.h"
#include <lvgl.h>

namespace display {

lv_obj_t *makeScreenListView(lv_obj_t *parent, lv_obj_t *title, lv_obj_t *bottomAnchor) {
  lv_obj_update_layout(parent);
  const int32_t top = lv_obj_get_y(title) + lv_obj_get_height(title) + 8;
  const int32_t bottom = lv_obj_get_y(bottomAnchor) - 8;
  return makeListView(parent, 10, top, lv_obj_get_width(parent) - 20, bottom - top);
}

} // namespace display
