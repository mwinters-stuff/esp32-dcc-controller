#include "DCCEXLoco.h"
#include "connection/wifi_control.h"
#include "definitions.h"
#include "display/BottomButtons.h"
#include "display/LvglWrapper.h"
#include "display/RosterList.h"
#include "utilities/RotaryEncoder.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

#define CHECK(condition)                                                                                               \
  do {                                                                                                                 \
    if (!(condition)) {                                                                                                \
      std::fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition);                               \
      std::exit(EXIT_FAILURE);                                                                                         \
    }                                                                                                                  \
  } while (false)

namespace display {
lv_obj_t *statusBarContent() { return lv_screen_active(); }

lv_obj_t *makeLabel(lv_obj_t *parent, const char *text, lv_align_t align, int32_t x, int32_t y, const std::string &,
                    const lv_font_t *font) {
  auto *label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
  lv_obj_align(label, align, x, y);
  return label;
}

BottomButtons makeBottomButtons(lv_obj_t *parent, const BottomButton &, const BottomButton &, const BottomButton &) {
  auto *button = lv_button_create(parent);
  lv_obj_set_size(button, 150, 40);
  lv_obj_align(button, LV_ALIGN_BOTTOM_LEFT, 10, -10);
  return {button, nullptr, nullptr};
}

lv_obj_t *makeListView(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height, const std::string &) {
  auto *list = lv_obj_create(parent);
  lv_obj_set_size(list, width, height);
  lv_obj_set_pos(list, x, y);
  return list;
}
} // namespace display

namespace {
class TestRosterScreen : public display::RosterListScreen {};

class ReplacementScreen : public display::Screen {
  void show(lv_obj_t *, std::weak_ptr<display::Screen>) override { lv_label_create(lvObj_); }
};

lv_point_t point;
lv_indev_state_t state = LV_INDEV_STATE_RELEASED;

void readTouch(lv_indev_t *, lv_indev_data_t *data) {
  data->point = point;
  data->state = state;
}

void touch(lv_indev_t *indev, int x, int y, bool pressed) {
  point = {x, y};
  state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
  lv_tick_inc(20);
  lv_indev_read(indev);
  lv_timer_handler();
}

void settle() {
  for (int i = 0; i < 80; ++i) {
    lv_tick_inc(20);
    lv_timer_handler();
  }
}

lv_point_t center(lv_obj_t *obj) {
  lv_area_t coords;
  lv_obj_get_coords(obj, &coords);
  return {(coords.x1 + coords.x2) / 2, (coords.y1 + coords.y2) / 2};
}

lv_obj_t *controlButton(const std::shared_ptr<display::RosterListItem> &item, int index) {
  auto *panel = lv_obj_get_child(item->getLvObj(), 1);
  auto *controls = lv_obj_get_child(panel, 1); // Reverse, Brake, Stop, Forward
  return lv_obj_get_child(controls, index);
}

void swipe(lv_indev_t *indev, int x1, int y1, int x2, int y2) {
  touch(indev, x1, y1, true);
  for (int i = 1; i <= 16; ++i) {
    touch(indev, x1 + (x2 - x1) * i / 16, y1 + (y2 - y1) * i / 16, true);
  }
  touch(indev, x2, y2, false);
  settle();
}

bool onScreen(const std::shared_ptr<display::RosterListItem> &item) {
  lv_area_t page;
  lv_area_t list;
  lv_obj_get_coords(item->getLvObj(), &page);
  lv_obj_get_content_coords(lv_obj_get_parent(item->getLvObj()), &list);
  return page.x1 == list.x1 && page.x2 == list.x2;
}
} // namespace

int main() {
  lv_init();
  lv_display_create(480, 480);
  auto *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, readTouch);

  Loco loco1(1), loco2(2), loco3(3);
  Loco::roster = {&loco1, &loco2, &loco3};
  auto screen = std::make_shared<TestRosterScreen>();
  screen->showScreen();
  auto first = screen->getItemByAddress(1);
  auto second = screen->getItemByAddress(2);
  auto third = screen->getItemByAddress(3);
  CHECK(first && second && third);
  auto *list = lv_obj_get_parent(first->getLvObj());
  lv_obj_update_layout(list);
  CHECK(lv_obj_get_width(first->getLvObj()) == lv_obj_get_content_width(list));
  CHECK(lv_obj_get_height(first->getLvObj()) == lv_obj_get_content_height(list));
  CHECK(lv_obj_get_scroll_bottom(first->getLvObj()) > 0);
  CHECK(onScreen(first));

  auto start = center(controlButton(first, 3));
  CHECK(start.x >= 300);
  swipe(indev, start.x, start.y, start.x - 300, start.y);
  CHECK(lv_obj_get_scroll_x(list) == lv_obj_get_content_width(list));
  CHECK(onScreen(second));
  CHECK(utilities::WifiControl::instance()->lastThrottleAddress == -1);

  start = center(controlButton(second, 3));
  swipe(indev, start.x, start.y, start.x - 300, start.y);
  CHECK(lv_obj_get_scroll_x(list) == 2 * lv_obj_get_content_width(list));
  CHECK(onScreen(third));

  swipe(indev, 220, 320, 220, 130);
  CHECK(lv_obj_get_scroll_y(third->getLvObj()) > 0);
  CHECK(lv_obj_get_scroll_x(list) == 2 * lv_obj_get_content_width(list));

  swipe(indev, 80, 180, 400, 180);
  CHECK(lv_obj_get_scroll_x(list) == lv_obj_get_content_width(list));
  CHECK(onScreen(second));

  CHECK(utilities::WifiControl::instance()->lastThrottleAddress == -1);
  start = center(controlButton(second, 1));
  touch(indev, start.x, start.y, true);
  touch(indev, start.x, start.y, false);
  CHECK(utilities::WifiControl::instance()->lastThrottleAddress == 2);

  Loco::roster = {&loco3, &loco2, &loco1};
  screen->refreshList();
  second = screen->getItemByAddress(2);
  CHECK(onScreen(second));
  CHECK(lv_obj_get_scroll_x(list) == lv_obj_get_content_width(list));

  Loco::roster = {&loco3, &loco1};
  screen->refreshList();
  CHECK(onScreen(screen->getItemByAddress(3)));
  Loco::roster.clear();
  screen->refreshList();
  CHECK(!screen->getItemByAddress(3));
  Loco::roster = {&loco1, &loco2};
  screen->refreshList();
  CHECK(onScreen(screen->getItemByAddress(1)));
  utilities::RotaryEncoder::instance()->rotate(1);
  settle();
  CHECK(onScreen(screen->getItemByAddress(2)));
  CHECK(lv_obj_get_scroll_x(list) == lv_obj_get_content_width(list));

  // Replacing the roster without pressing Back (as the post-wake reconnect does)
  // must release it, so a late roster message cannot touch deleted widgets.
  ReplacementScreen replacement;
  replacement.showScreen();
  CHECK(!screen->getItemByAddress(1));
  lv_msg_send(MSG_DCC_ROSTER_LIST_RECEIVED, nullptr);
  utilities::RotaryEncoder::instance()->rotate(1);
  settle();
  CHECK(!screen->getItemByAddress(1));
  CHECK(lv_obj_get_child_count(lv_screen_active()) == 1);

  lv_deinit();
  std::puts("Roster UI checks passed");
  return EXIT_SUCCESS;
}
