#include "display/LvglWrapper.h"
#include <gtest/gtest.h>

namespace {
lv_obj_t *layoutParent;
lv_obj_t list;
lv_obj_t *listParent;
bool layoutUpdated;
} // namespace

void lv_obj_update_layout(lv_obj_t *obj) {
  layoutParent = obj;
  layoutUpdated = true;
}

int32_t lv_obj_get_y(const lv_obj_t *obj) {
  EXPECT_TRUE(layoutUpdated);
  return obj->y;
}

int32_t lv_obj_get_width(const lv_obj_t *obj) {
  EXPECT_TRUE(layoutUpdated);
  return obj->width;
}

int32_t lv_obj_get_height(const lv_obj_t *obj) {
  EXPECT_TRUE(layoutUpdated);
  return obj->height;
}

namespace display {
lv_obj_t *makeListView(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height, const std::string &) {
  listParent = parent;
  list = {x, y, width, height};
  return &list;
}
} // namespace display

TEST(ScreenListView, FitsBetweenTitleAndBottomAnchorAcrossScreenSizes) {
  for (const int width : {320, 720}) {
    lv_obj_t parent{0, 0, width, 480};
    lv_obj_t title{0, 8, 100, 36};
    lv_obj_t bottomAnchor{0, 400, 100, 40};
    layoutUpdated = false;
    layoutParent = nullptr;
    listParent = nullptr;

    EXPECT_EQ(display::makeScreenListView(&parent, &title, &bottomAnchor), &list);
    EXPECT_EQ(layoutParent, &parent);
    EXPECT_EQ(listParent, &parent);
    EXPECT_EQ(list.x, 10);
    EXPECT_EQ(list.y, 52);
    EXPECT_EQ(list.width, width - 20);
    EXPECT_EQ(list.height, 340);
  }
}

TEST(ScreenListView, UsesStatusLabelAboveButtonsAsBottomAnchor) {
  lv_obj_t parent{0, 0, 320, 480};
  lv_obj_t title{0, 8, 100, 36};
  lv_obj_t statusLabel{0, 380, 100, 20};
  layoutUpdated = false;

  display::makeScreenListView(&parent, &title, &statusLabel);
  EXPECT_EQ(list.y + list.height, 372);
}
