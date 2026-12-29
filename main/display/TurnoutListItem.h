#pragma once
#include "LvglWrapper.h"
#include "images/CustomImages.h"
#include "include/lvgl/core/lv_obj.h"
#include "include/lvgl/core/lv_obj_pos.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/core/lv_obj_style_gen.h"
#include "include/lvgl/draw/lv_image_dsc.h"
#include "include/lvgl/layouts/lv_flex.h"
#include "include/lvgl/lv_types.h"
#include "include/lvgl/widgets/lv_label.h"
#include <cstddef>
#include <esp_log.h>
#include <lvgl.h>
#include <string>
#include <utility>

namespace display {

class TurnoutListItem {
public:
  lv_obj_t *parentObj;
  size_t index;

  TurnoutListItem(lv_obj_t *parent, size_t index, int turnoutId, std::string name, bool thrown)
      : parentObj(parent), index(index), turnoutId(turnoutId), name(std::move(name)), thrown(thrown) {
    lvObj = makeListItemButton(parent, getImage(), getDisplayName().c_str(), LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_event_bubble(lvObj, true);
    lv_obj_set_flex_align(lvObj, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_height(lvObj, 48);
    lv_obj_set_style_margin_bottom(lvObj, 2, LV_PART_MAIN);
    setStylePart(lvObj, "list.item", LV_PART_MAIN);
    setStylePart(lvObj, "list.item.selected", LV_STATE_CHECKED);
  }

  lv_obj_t *getLvObj() const { return lvObj; }

  void updateThrown(bool thrown) {
    this->thrown = thrown;
    listItemSetIcon(lvObj, getImage());
  }

  std::string getDisplayName() const {
    return name; // + " (" + (thrown ? "Thrown" : "Closed") + ")";
  }

  lv_image_dsc_t const *getImage() const {
    if (thrown) {
      return &turnoutclosed;
    } else {
      return &turnoutopen;
    }
  }

  int getTurnoutId() const { return turnoutId; }

  bool isThrown() const { return thrown; }

private:
  lv_obj_t *lvObj;
  int turnoutId;
  std::string name;
  bool thrown = false;
};
} // namespace display
