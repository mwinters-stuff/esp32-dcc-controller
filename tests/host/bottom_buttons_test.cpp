#include "display/BottomButtons.h"
#include <array>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

struct lv_event_t {
  void *userData;
};

namespace {
struct EventHandler {
  lv_event_cb_t callback;
  lv_event_code_t code;
  void *userData;
};

struct ButtonRecord {
  lv_obj_t obj;
  lv_obj_t *parent;
  std::string text;
  int32_t width;
  int32_t height;
  lv_align_t align;
  int32_t xOffset;
  int32_t yOffset;
  std::string style;
  std::vector<EventHandler> handlers;
  bool deleted = false;
};

std::array<ButtonRecord, 3> records;
size_t count;

void sendEvent(ButtonRecord &record, lv_event_code_t code) {
  if (code == LV_EVENT_DELETE) {
    ASSERT_FALSE(record.deleted);
    record.deleted = true;
  }
  for (const auto &handler : record.handlers) {
    if (handler.code == code) {
      lv_event_t event{handler.userData};
      handler.callback(&event);
    }
  }
}

class BottomButtonsTest : public ::testing::Test {
  void SetUp() override {
    records = {};
    count = 0;
  }

  void TearDown() override {
    for (size_t i = 0; i < count; ++i) {
      if (!records[i].deleted) {
        sendEvent(records[i], LV_EVENT_DELETE);
      }
    }
  }
};
} // namespace

namespace display {
lv_obj_t *makeButton(lv_obj_t *parent, const char *text, int32_t width, int32_t height, lv_align_t align,
                     int32_t xOffset, int32_t yOffset, const std::string &style, const lv_font_t *) {
  auto &record = records.at(count++);
  record.parent = parent;
  record.text = text;
  record.width = width;
  record.height = height;
  record.align = align;
  record.xOffset = xOffset;
  record.yOffset = yOffset;
  record.style = style;
  return &record.obj;
}
} // namespace display

void lv_obj_add_event_cb(lv_obj_t *obj, lv_event_cb_t callback, lv_event_code_t code, void *userData) {
  for (auto &record : records) {
    if (&record.obj == obj) {
      record.handlers.push_back({callback, code, userData});
      return;
    }
  }
  ADD_FAILURE() << "Callback registered on an unknown button";
}

void *lv_event_get_user_data(lv_event_t *event) { return event->userData; }

TEST_F(BottomButtonsTest, CreatesThreeAlignedButtonsAndRoutesCallbacks) {
  lv_obj_t parent;
  int clicks[3] = {};
  auto buttons = display::makeBottomButtons(&parent,
                                            {"Back", "button.secondary",
                                             [&](lv_event_t *) {
                                               ++clicks[0];
                                             },
                                             100},
                                            {"Save", "button.primary",
                                             [&](lv_event_t *) {
                                               ++clicks[1];
                                             }},
                                            {"Connect", "button.primary", [&](lv_event_t *) {
                                               ++clicks[2];
                                             }});
  ASSERT_EQ(count, 3u);
  EXPECT_EQ(buttons.left, &records[0].obj);
  EXPECT_EQ(buttons.middle, &records[1].obj);
  EXPECT_EQ(buttons.right, &records[2].obj);
  const lv_align_t aligns[] = {LV_ALIGN_BOTTOM_LEFT, LV_ALIGN_BOTTOM_MID, LV_ALIGN_BOTTOM_RIGHT};
  const int offsets[] = {8, 0, -8};
  const char *labels[] = {"Back", "Save", "Connect"};
  for (size_t i = 0; i < count; ++i) {
    EXPECT_EQ(records[i].parent, &parent);
    EXPECT_EQ(records[i].text, labels[i]);
    EXPECT_EQ(records[i].align, aligns[i]);
    EXPECT_EQ(records[i].xOffset, offsets[i]);
    EXPECT_EQ(records[i].yOffset, -12);
    EXPECT_EQ(records[i].height, 40);
    ASSERT_EQ(records[i].handlers.size(), 2u);
    EXPECT_EQ(records[i].handlers[0].code, LV_EVENT_CLICKED);
    EXPECT_EQ(records[i].handlers[1].code, LV_EVENT_DELETE);
    sendEvent(records[i], LV_EVENT_CLICKED);
    EXPECT_EQ(clicks[i], 1);
  }
  EXPECT_EQ(records[0].width, 100);
  EXPECT_EQ(records[1].width, 150);
  EXPECT_EQ(records[0].style, "button.secondary");
  EXPECT_EQ(records[1].style, "button.primary");
}

TEST_F(BottomButtonsTest, LeavesUnspecifiedSlotsEmpty) {
  lv_obj_t parent;
  auto buttons = display::makeBottomButtons(&parent, {}, {}, {"Connect"});
  ASSERT_EQ(count, 1u);
  EXPECT_EQ(buttons.left, nullptr);
  EXPECT_EQ(buttons.middle, nullptr);
  EXPECT_EQ(buttons.right, &records[0].obj);
  EXPECT_EQ(records[0].align, LV_ALIGN_BOTTOM_RIGHT);
  EXPECT_TRUE(records[0].handlers.empty());
}

TEST_F(BottomButtonsTest, PreservesHandlerStateAndSurvivesDeletionDuringClick) {
  lv_obj_t parent;
  auto lifetime = std::make_shared<int>(0);
  std::weak_ptr<int> weak = lifetime;
  int observed = 0;
  display::makeBottomButtons(
      &parent, {"Back", "button.secondary", [lifetime, &weak, &observed, calls = 0](lv_event_t *) mutable {
                  observed = ++calls;
                  if (calls == 2) {
                    sendEvent(records[0], LV_EVENT_DELETE);
                    EXPECT_FALSE(weak.expired());
                    ++*lifetime;
                  }
                }});
  lifetime.reset();

  sendEvent(records[0], LV_EVENT_CLICKED);
  EXPECT_EQ(observed, 1);
  EXPECT_FALSE(weak.expired());
  sendEvent(records[0], LV_EVENT_CLICKED);
  EXPECT_EQ(observed, 2);
  EXPECT_TRUE(weak.expired());
}
