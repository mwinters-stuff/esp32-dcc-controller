#pragma once
#include "include/lvgl/api_map/lv_api_map_v8.h"
#include "include/lvgl/core/lv_anim.h"
#include "include/lvgl/core/lv_area.h"
#include "include/lvgl/core/lv_event.h"
#include "include/lvgl/core/lv_obj.h"
#include "include/lvgl/core/lv_obj_event.h"
#include "include/lvgl/core/lv_obj_pos.h"
#include "include/lvgl/core/lv_obj_scroll.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/core/lv_obj_style_gen.h"
#include "include/lvgl/draw/lv_color.h"
#include "include/lvgl/font/lv_font.h"
#include "include/lvgl/font/lv_symbol_def.h"
#include "include/lvgl/font/lv_text.h"
#include "include/lvgl/layouts/lv_flex.h"
#include "include/lvgl/lv_types.h"
#include "include/lvgl/widgets/lv_bar.h"
#include "include/lvgl/widgets/lv_label.h"
#include <DCCEXLoco.h>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <esp_log.h>
#include <functional>
#include <lvgl.h>
#include <string>
#include <unordered_map>
#include <utility>

namespace display {

class RosterListItem {
public:
  using ThrottleCallback = std::function<void(int address, int speed, Direction direction)>;
  using StopCallback = std::function<void(int address)>;
  using FunctionCallback = std::function<void(int address, int function, bool on)>;

  lv_obj_t *parentObj;
  size_t index;

  RosterListItem(lv_obj_t *parent, size_t index, Loco *loco, ThrottleCallback onThrottle, StopCallback onStop,
                 FunctionCallback onFunction)
      : parentObj(parent), index(index), throttleCallback_(std::move(onThrottle)), stopCallback_(std::move(onStop)),
        functionCallback_(std::move(onFunction)) {
    if (loco) {
      address = loco->getAddress();
      const char *locoName = loco->getName();
      if (locoName != nullptr && locoName[0] != '\0') {
        name = locoName;
      } else {
        name = "Loco " + std::to_string(address);
      }
      speed_ = loco->getSpeed();
      direction_ = loco->getDirection();
      functionMap_ = loco->getFunctionStates();
    }

    lvObj = lv_obj_create(parent);
    lv_obj_set_width(lvObj, lv_pct(100));
    lv_obj_set_height(lvObj, lv_pct(100));
    lv_obj_set_scroll_dir(lvObj, LV_DIR_VER);
    lv_obj_set_style_pad_top(lvObj, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(lvObj, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_left(lvObj, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_right(lvObj, 8, LV_PART_MAIN);
    lv_obj_set_flex_flow(lvObj, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(lvObj, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

    headerRow_ = lv_obj_create(lvObj);
    makeFlatContainer_(headerRow_);
    lv_obj_set_width(headerRow_, lv_pct(100));
    lv_obj_set_height(headerRow_, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(headerRow_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(headerRow_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(headerRow_, 4, LV_PART_MAIN);

    nameLabel_ = lv_label_create(headerRow_);
    lv_obj_set_width(nameLabel_, lv_pct(100));
    lv_obj_set_height(nameLabel_, lv_font_get_line_height(&lv_font_montserrat_30));
    lv_label_set_long_mode(nameLabel_, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_font(nameLabel_, &lv_font_montserrat_30, LV_PART_MAIN);
    lv_label_set_text(nameLabel_, getDisplayName().c_str());

    // Speed control row with left and right arrows and speed bar
    speedRow_ = lv_obj_create(headerRow_);
    makeFlatContainer_(speedRow_);
    lv_obj_set_width(speedRow_, lv_pct(100));
    lv_obj_set_height(speedRow_, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(speedRow_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(speedRow_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(speedRow_, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_row(speedRow_, 10, LV_PART_MAIN);

    arrowLeft_ = lv_label_create(speedRow_);
    lv_label_set_text(arrowLeft_, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(arrowLeft_, &lv_font_montserrat_30, LV_PART_MAIN);

    speedBar_ = lv_bar_create(speedRow_);
    lv_obj_set_flex_grow(speedBar_, 1);
    lv_bar_set_range(speedBar_, 0, 126);

    arrowRight_ = lv_label_create(speedRow_);
    lv_label_set_text(arrowRight_, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_font(arrowRight_, &lv_font_montserrat_30, LV_PART_MAIN);

    // Additional controls
    expandedPanel_ = lv_obj_create(lvObj);
    makeFlatContainer_(expandedPanel_);
    lv_obj_set_width(expandedPanel_, lv_pct(100));
    lv_obj_set_height(expandedPanel_, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(expandedPanel_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_top(expandedPanel_, 4, LV_PART_MAIN);
    lv_obj_set_style_pad_row(expandedPanel_, 4, LV_PART_MAIN);

    // First row of controls - speed controls
    controlsRow1_ = lv_obj_create(expandedPanel_);
    makeFlatContainer_(controlsRow1_);
    lv_obj_set_width(controlsRow1_, lv_pct(100));
    lv_obj_set_height(controlsRow1_, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(controlsRow1_, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(controlsRow1_, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_row(controlsRow1_, 6, LV_PART_MAIN);
    lv_obj_set_flex_align(controlsRow1_, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    btnSpeedDown_ = lv_btn_create(controlsRow1_);
    lv_obj_add_event_cb(btnSpeedDown_, &RosterListItem::event_speed_down_trampoline, LV_EVENT_CLICKED, this);
    lv_obj_t *lblSpeedDown = lv_label_create(btnSpeedDown_);
    lv_label_set_text(lblSpeedDown, LV_SYMBOL_MINUS);
    lv_obj_set_style_text_font(lblSpeedDown, &lv_font_montserrat_30, LV_PART_MAIN);

    expandedSpeedLabel_ = lv_label_create(controlsRow1_);
    lv_obj_set_style_text_font(expandedSpeedLabel_, &lv_font_montserrat_24, LV_PART_MAIN);

    btnSpeedUp_ = lv_btn_create(controlsRow1_);
    lv_obj_add_event_cb(btnSpeedUp_, &RosterListItem::event_speed_up_trampoline, LV_EVENT_CLICKED, this);
    lv_obj_t *lblSpeedUp = lv_label_create(btnSpeedUp_);
    lv_label_set_text(lblSpeedUp, LV_SYMBOL_PLUS);
    lv_obj_set_style_text_font(lblSpeedUp, &lv_font_montserrat_30, LV_PART_MAIN);

    lv_obj_update_layout(speedRow_);
    lv_obj_update_layout(controlsRow1_);

    // Second row of controls
    controlsRow2_ = lv_obj_create(expandedPanel_);
    makeFlatContainer_(controlsRow2_);
    lv_obj_set_width(controlsRow2_, lv_pct(100));
    lv_obj_set_height(controlsRow2_, lv_obj_get_height(controlsRow1_));
    lv_obj_set_flex_flow(controlsRow2_, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(controlsRow2_, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_row(controlsRow2_, 6, LV_PART_MAIN);
    lv_obj_set_flex_align(controlsRow2_, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);


    btnReverse_ = lv_btn_create(controlsRow2_);
    lv_obj_add_event_cb(btnReverse_, &RosterListItem::event_reverse_trampoline, LV_EVENT_CLICKED, this);
    lv_obj_t *lblReverse = lv_label_create(btnReverse_);
    lv_label_set_text(lblReverse, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_font(lblReverse, &lv_font_montserrat_30, LV_PART_MAIN);
    lv_obj_set_width(btnReverse_, lv_obj_get_width(btnSpeedDown_));
    lv_obj_align(lblReverse, LV_ALIGN_CENTER, 0, 0);
    
    btnBrake_ = lv_btn_create(controlsRow2_);
    lv_obj_set_flex_grow(btnBrake_, 1);
    lv_obj_add_event_cb(btnBrake_, &RosterListItem::event_brake_trampoline, LV_EVENT_CLICKED, this);
    lv_obj_t *lblBrake = lv_label_create(btnBrake_);
    lv_label_set_text(lblBrake, "Brake");
    lv_obj_set_style_text_font(lblBrake, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_align(lblBrake, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_height(btnBrake_, lv_pct(100));
    lv_obj_align(lblBrake, LV_ALIGN_CENTER, 0, 0);

    btnStop_ = lv_btn_create(controlsRow2_);
    lv_obj_set_flex_grow(btnStop_, 1);
    lv_obj_add_event_cb(btnStop_, &RosterListItem::event_stop_trampoline, LV_EVENT_CLICKED, this);
    lv_obj_t *lblStop = lv_label_create(btnStop_);
    lv_label_set_text(lblStop, "Stop");
    lv_obj_set_style_text_font(lblStop, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_set_style_text_align(lblStop, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_set_height(btnStop_, lv_pct(100));
    lv_obj_align(lblStop, LV_ALIGN_CENTER, 0, 0);


    btnForward_ = lv_btn_create(controlsRow2_);
    lv_obj_add_event_cb(btnForward_, &RosterListItem::event_forward_trampoline, LV_EVENT_CLICKED, this);
    lv_obj_t *lblForward = lv_label_create(btnForward_);
    lv_label_set_text(lblForward, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_font(lblForward, &lv_font_montserrat_30, LV_PART_MAIN);
    lv_obj_set_width(btnForward_, lv_obj_get_width(btnSpeedUp_));
    lv_obj_align(lblForward, LV_ALIGN_CENTER, 0, 0);


    functionsLabel_ = lv_label_create(expandedPanel_);
    lv_label_set_text(functionsLabel_, "Functions");
    lv_obj_set_style_text_font(functionsLabel_, &lv_font_montserrat_24, LV_PART_MAIN);

    functionsContainer_ = lv_obj_create(expandedPanel_);
    makeFlatContainer_(functionsContainer_);
    lv_obj_set_width(functionsContainer_, lv_pct(100));
    lv_obj_set_height(functionsContainer_, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(functionsContainer_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_column(functionsContainer_, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_row(functionsContainer_, 2, LV_PART_MAIN);

    if (loco) {
      buildFunctionButtons_(loco);
    }
    updateState(speed_, direction_, functionMap_);
  }

  lv_obj_t *getLvObj() const { return lvObj; }

  std::string getDisplayName() const { return name; }

  int getAddress() const { return address; }

  void updateState(int speed, Direction direction, int functionMap) {
    speed_ = speed;
    if (speed_ < 0) {
      speed_ = 0;
    } else if (speed_ > 126) {
      speed_ = 126;
    } 
    
    direction_ = direction;
    functionMap_ = functionMap;

    lv_bar_set_value(speedBar_, speed_, LV_ANIM_OFF);

    char speedText[32];
    std::snprintf(speedText, sizeof(speedText), "Speed: %d %s", speed_, direction_ == Forward ? "Forward" : "Reverse");
    lv_label_set_text(expandedSpeedLabel_, speedText);
    lv_obj_set_style_text_opa(arrowLeft_, direction_ == Reverse ? LV_OPA_COVER : LV_OPA_30, LV_PART_MAIN);
    lv_obj_set_style_text_opa(arrowRight_, direction_ == Forward ? LV_OPA_COVER : LV_OPA_30, LV_PART_MAIN);

    if (speed_ == 0) {
      if(direction_ == Forward){
        lv_obj_remove_state(btnReverse_, LV_STATE_DISABLED);
        lv_obj_add_state(btnForward_, LV_STATE_DISABLED);
      }else{
        lv_obj_remove_state(btnForward_, LV_STATE_DISABLED);
        lv_obj_add_state(btnReverse_, LV_STATE_DISABLED);
      }

      lv_obj_remove_state(btnSpeedUp_, LV_STATE_DISABLED);
      lv_obj_add_state(btnSpeedDown_, LV_STATE_DISABLED);

    } else {
      lv_obj_add_state(btnReverse_, LV_STATE_DISABLED);
      lv_obj_add_state(btnForward_, LV_STATE_DISABLED);

      if(speed_ == 126) {
        lv_obj_add_state(btnSpeedUp_, LV_STATE_DISABLED);
      } else {
        lv_obj_remove_state(btnSpeedUp_, LV_STATE_DISABLED);
      }
      lv_obj_remove_state(btnSpeedDown_, LV_STATE_DISABLED);
    }

    for (const auto &entry : functionButtons_) {
      const bool on = (functionMap_ & (1 << entry.first)) != 0;
      if (on) {
        lv_obj_add_state(entry.second, LV_STATE_CHECKED);
      } else {
        lv_obj_remove_state(entry.second, LV_STATE_CHECKED);
      }
    }

  }

private:
  lv_obj_t *lvObj;
  lv_obj_t *headerRow_ = nullptr;
  lv_obj_t *speedRow_ = nullptr;
  lv_obj_t *nameLabel_ = nullptr;
  lv_obj_t *arrowLeft_ = nullptr;
  lv_obj_t *arrowRight_ = nullptr;
  lv_obj_t *speedBar_ = nullptr;

  lv_obj_t *expandedPanel_ = nullptr;
  lv_obj_t *controlsRow1_ = nullptr;
  lv_obj_t *controlsRow2_ = nullptr;
  lv_obj_t *btnReverse_ = nullptr;
  lv_obj_t *btnBrake_ = nullptr;
  lv_obj_t *btnStop_ = nullptr;
  lv_obj_t *btnForward_ = nullptr;
  lv_obj_t *btnSpeedDown_ = nullptr;
  lv_obj_t *btnSpeedUp_ = nullptr;
  lv_obj_t *expandedSpeedLabel_ = nullptr;
  lv_obj_t *functionsLabel_ = nullptr;
  lv_obj_t *functionsContainer_ = nullptr;

  std::unordered_map<int, lv_obj_t *> functionButtons_;

  int address;
  std::string name;
  int speed_ = 0;
  Direction direction_ = Forward;
  int functionMap_ = 0;
  ThrottleCallback throttleCallback_;
  StopCallback stopCallback_;
  FunctionCallback functionCallback_;

  static void makeFlatContainer_(lv_obj_t *obj) {
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
  }

  void buildFunctionButtons_(Loco *loco) {
    for (int fn = 0; fn <= 27; ++fn) {
      const char *functionName = loco->getFunctionName(fn);
      if (functionName == nullptr || functionName[0] == '\0') {
        continue;
      }

      lv_obj_t *btn = lv_btn_create(functionsContainer_);
      lv_obj_set_width(btn, lv_pct(100));
      lv_obj_set_checkable(btn, true);
      lv_obj_set_style_text_font(btn, &lv_font_montserrat_20, LV_PART_MAIN);
      lv_obj_add_event_cb(btn, &RosterListItem::event_function_trampoline, LV_EVENT_CLICKED, this);

      char btnLabel[64];
      std::snprintf(btnLabel, sizeof(btnLabel), "F%d", fn);

      int functionNameStart = 0;
      if (strncmp(functionName, btnLabel, 2) == 0) {
        functionNameStart = 2;
      }

      std::snprintf(btnLabel, sizeof(btnLabel), "F%d %s", fn, &functionName[functionNameStart]);
      lv_obj_t *lbl = lv_label_create(btn);
      lv_label_set_text(lbl, btnLabel);

      functionButtons_[fn] = btn;
    }
  }

  int functionFromButton_(lv_obj_t *btn) const {
    for (const auto &entry : functionButtons_) {
      if (entry.second == btn) {
        return entry.first;
      }
    }
    return -1;
  }

  static void event_reverse_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleReverseClick_(e);
    }
  }

  static void event_brake_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleBrakeClick_(e);
    }
  }

  static void event_stop_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleStopClick_(e);
    }
  }

  static void event_forward_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleForwardClick_(e);
    }
  }

  static void event_speed_down_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleSpeedDeltaClick_(e, -5);
    }
  }

  static void event_speed_up_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleSpeedDeltaClick_(e, 5);
    }
  }

  static void event_function_trampoline(lv_event_t *e) {
    auto *self = static_cast<RosterListItem *>(lv_event_get_user_data(e));
    if (self) {
      self->handleFunctionClick_(e);
    }
  }

  void handleReverseClick_(lv_event_t *e) {
    lv_event_stop_bubbling(e);
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || !throttleCallback_) {
      return;
    }
    throttleCallback_(address, speed_, Reverse);
  }

  void handleBrakeClick_(lv_event_t *e) {
    lv_event_stop_bubbling(e);
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || !throttleCallback_) {
      return;
    }
    throttleCallback_(address, 0, direction_);
  }

  void handleStopClick_(lv_event_t *e) {
    lv_event_stop_bubbling(e);
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || !stopCallback_) {
      return;
    }
    stopCallback_(address);
  }

  void handleForwardClick_(lv_event_t *e) {
    lv_event_stop_bubbling(e);
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || !throttleCallback_) {
      return;
    }
    throttleCallback_(address, speed_, Forward);
  }

  void handleSpeedDeltaClick_(lv_event_t *e, int delta) {
    lv_event_stop_bubbling(e);
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || !throttleCallback_) {
      return;
    }

    int newSpeed = speed_ + delta;
    if (newSpeed < 0) {
      newSpeed = 0;
    } else if (newSpeed > 126) {
      newSpeed = 126;
    }
    throttleCallback_(address, newSpeed, direction_);
  }

  void handleFunctionClick_(lv_event_t *e) {
    lv_event_stop_bubbling(e);
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || !functionCallback_) {
      return;
    }

    lv_obj_t *btn = static_cast<lv_obj_t *>(lv_event_get_target(e));
    const int function = functionFromButton_(btn);
    if (function < 0) {
      return;
    }

    const bool on = lv_obj_has_state(btn, LV_STATE_CHECKED);
    functionCallback_(address, function, on);
  }
};
} // namespace display
