/**
 * @file LvglWrapper.cpp
 * @brief Convenience factory functions for creating and styling LVGL widgets.
 *
 * Wraps common LVGL object-creation patterns (labels, buttons, lists, layouts,
 * text areas, keyboards) so screens can build their UI with less boilerplate.
 * All functions must be called from the LVGL task.
 */
#include "LvglWrapper.h"
#include "esp_log.h"
#include "include/lvgl/api_map/lv_api_map_v8.h"
#include "include/lvgl/config/lv_conf_internal.h"
#include "include/lvgl/core/lv_area.h"
#include "include/lvgl/core/lv_obj.h"
#include "include/lvgl/core/lv_obj_pos.h"
#include "include/lvgl/core/lv_obj_scroll.h"
#include "include/lvgl/core/lv_obj_style.h"
#include "include/lvgl/core/lv_obj_style_gen.h"
#include "include/lvgl/core/lv_obj_tree.h"
#include "include/lvgl/display/lv_display.h"
#include "include/lvgl/draw/lv_color.h"
#include "include/lvgl/draw/lv_image_dsc.h"
#include "include/lvgl/layouts/lv_flex.h"
#include "include/lvgl/lv_types.h"
#include "include/lvgl/widgets/lv_button.h"
#include "include/lvgl/widgets/lv_image.h"
#include "include/lvgl/widgets/lv_keyboard.h"
#include "include/lvgl/widgets/lv_label.h"
#include "include/lvgl/widgets/lv_spinner.h"
#include "include/lvgl/widgets/lv_textarea.h"
#include "ui/LvglTheme.h"
#include <cstddef>
#include <cstdint>
#include <string>
namespace display {

static const char *TAG = "LVGL_WRAPPER";

// Applies a named style from the active LvglTheme to the whole widget
// (LV_PART_MAIN + LV_STATE_DEFAULT).
void setStyle(lv_obj_t *widget, const std::string &styleName) {
  auto theme = ui::LvglTheme::active();
  if (theme == nullptr) {
    ESP_LOGW(TAG, "No active theme set (setStyle), cannot apply style '%s'", styleName.c_str());
    return;
  }
  auto s = theme->get(styleName);
  if (s) {
    // ESP_LOGI(TAG, "Applying style '%s' to widget %p", styleName.c_str(), (void *)widget);
    s->applyTo(widget);
  }
}

// Applies a named style from the active LvglTheme to a specific part/state
// selector on the widget.
void setStylePart(lv_obj_t *widget, const std::string &styleName, lv_style_selector_t selector) {
  auto theme = ui::LvglTheme::active();
  if (theme == nullptr) {
    ESP_LOGW(TAG, "No active theme set (setStylePart), cannot apply style '%s'", styleName.c_str());
    return;
  }
  auto s = theme->get(styleName);
  if (s) {
    // ESP_LOGI(TAG, "Applying style part '%s' to widget %p", styleName.c_str(), (void *)widget);
    s->applyTo(widget, selector);
  }
}

// Returns the currently displayed LVGL screen.
lv_obj_t *getActiveScreen() { return lv_screen_active(); }

// Creates a label with the given text, alignment and pixel offset, then applies
// the named style if provided.
lv_obj_t *makeLabel(lv_obj_t *parent, const char *text, lv_align_t align, int32_t x_ofs, int32_t y_ofs,
                    const std::string &styleName, const lv_font_t *font) {
  lv_obj_t *label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_align(label, align, x_ofs, y_ofs);
  setStyle(label, styleName);
  if (font != nullptr) {
    lv_obj_set_style_text_font(label, font, 0);
  }
  return label;
}

// Creates a styled button with a text label, explicit dimensions, alignment
// and optional style name.
lv_obj_t *makeButton(lv_obj_t *parent, const char *text, int32_t width, int32_t height, lv_align_t align, int32_t x_ofs,
                     int32_t y_ofs, const std::string &styleName, const lv_font_t *font) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_size(btn, width, height);
  lv_obj_align(btn, align, x_ofs, y_ofs);
  setStyle(btn, styleName);

  lv_obj_t *label = lv_label_create(btn);
  lv_label_set_text(label, text);
  lv_obj_center(label);
  if (font != nullptr) {
    lv_obj_set_style_text_font(label, font, 0);
  }
  return btn;
}

// Creates a scrollable flex-column list positioned at (x, y).
lv_obj_t *makeListView(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height,
                       const std::string &styleName) {
  lv_obj_t *list = lv_obj_create(parent);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_align(list, LV_ALIGN_TOP_LEFT, x, y);
  lv_obj_set_size(list, width, height);
  setStyle(list, styleName);
  lv_obj_set_scroll_dir(list, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);

  return list;
}

// Updates the text label of a list item button.
void listItemSetText(lv_obj_t *btn, const char *text) {

  uint32_t i;
  for (i = 0; i < lv_obj_get_child_cnt(btn); i++) {
    lv_obj_t *child = lv_obj_get_child(btn, i);
    if (lv_obj_check_type(child, &lv_label_class)) {
      lv_label_set_text(child, text);
    }
  }
}

// Replaces the icon image on a list button.
void listItemSetIcon(lv_obj_t *btn, const lv_image_dsc_t *icon) {

  uint32_t i;
  for (i = 0; i < lv_obj_get_child_cnt(btn); i++) {
    lv_obj_t *child = lv_obj_get_child(btn, i);
    if (lv_obj_check_type(child, &lv_image_class)) {
      lv_image_set_src(child, icon);
    }
  }
}

const char *listItemGetText(lv_obj_t *btn) {
  for (uint32_t i = 0; i < lv_obj_get_child_cnt(btn); ++i) {
    lv_obj_t *child = lv_obj_get_child(btn, i);
    if (lv_obj_check_type(child, &lv_label_class)) {
      return lv_label_get_text(child);
    }
  }
  return "";
}

// Adds a button row with a leading icon and label.
lv_obj_t *makeListItemButton(lv_obj_t *list, const void *icon, const char *txt, const lv_label_long_mode_t mode) {

  lv_obj_t *obj = lv_button_create(list);
  lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);

#if LV_USE_IMAGE == 1
  if (icon) {
    lv_obj_t *img = lv_image_create(obj);
    lv_image_set_src(img, icon);
  }
#endif

  if (txt) {
    lv_obj_t *label = lv_label_create(obj);
    lv_label_set_text(label, txt);
    lv_label_set_long_mode(label, mode);
    lv_obj_set_flex_grow(label, 1);
  }

  return obj;
}

// Creates an animated arc spinner of the given diameter centred at (x, y).
lv_obj_t *makeSpinner(lv_obj_t *parent, int32_t x, int32_t y, int32_t size, uint16_t speed) {
  lv_obj_t *spinner = lv_spinner_create(parent);
  lv_spinner_set_anim_params(spinner, speed, 60);
  lv_obj_set_size(spinner, size, size);
  lv_obj_align(spinner, LV_ALIGN_CENTER, x, y);
  lv_obj_set_hidden(spinner, false);
  return spinner;
}

// Creates a flex column layout container with the given dimensions, padding
// removed and children packed to the top-left.
lv_obj_t *makeVerticalLayout(lv_obj_t *parent, int32_t width, int32_t height) {
  lv_obj_t *layout = lv_obj_create(parent);
  // Default alignment: top-left
  lv_obj_align(layout, LV_ALIGN_TOP_LEFT, 0, 0);

  // Flexible vertical layout
  lv_obj_set_flex_flow(layout, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(layout,
                        LV_FLEX_ALIGN_START,  // main axis (top to bottom)
                        LV_FLEX_ALIGN_START,  // cross axis (left)
                        LV_FLEX_ALIGN_START); // track alignment

  // Size
  lv_obj_set_size(layout, width, height);

  // No borders, padding, or background
  lv_obj_set_style_bg_opa(layout, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(layout, 0, 0);
  lv_obj_set_style_outline_width(layout, 0, 0);
  lv_obj_set_style_pad_all(layout, 0, 0);
  lv_obj_set_style_pad_gap(layout, 4, 0);
  lv_obj_set_scrollable(layout, false);

  return layout;
}

// Creates a flex row layout container with the given dimensions, padding
// removed and children packed to the top-left.
lv_obj_t *makeHorizontalLayout(lv_obj_t *parent, int32_t width, int32_t height) {
  lv_obj_t *layout = lv_obj_create(parent);

  // Default alignment: top-left
  lv_obj_align(layout, LV_ALIGN_TOP_LEFT, 0, 0);

  // Flexible horizontal layout
  lv_obj_set_flex_flow(layout, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(layout,
                        LV_FLEX_ALIGN_START,  // main axis (left to right)
                        LV_FLEX_ALIGN_CENTER, // cross axis (vertically centered)
                        LV_FLEX_ALIGN_START); // track alignment

  // Size
  lv_obj_set_size(layout, width, height);

  // Remove outlines, borders, and padding for a clean look
  lv_obj_set_style_bg_opa(layout, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(layout, 0, 0);
  lv_obj_set_style_outline_width(layout, 0, 0);
  lv_obj_set_style_pad_all(layout, 0, 0);
  lv_obj_set_style_pad_gap(layout, 4, 0);
  lv_obj_set_scrollable(layout, false);

  return layout;
}

// Creates a text-area with placeholder text, optional password masking and
// optional single-line mode.
lv_obj_t *makeTextArea(lv_obj_t *parent, const std::string &placeholder, bool password, bool one_line) {
  lv_obj_t *ta = lv_textarea_create(parent);
  lv_obj_set_flex_grow(ta, 1);

  // Configure behavior
  lv_textarea_set_placeholder_text(ta, placeholder.c_str());
  lv_textarea_set_one_line(ta, one_line);
  lv_textarea_set_password_mode(ta, password);

  // Default style (optional)
  lv_obj_set_style_pad_all(ta, 4, 0);
  return ta;
}

// Creates a square button whose label contains an LVGL symbol string (e.g.
// LV_SYMBOL_CLOSE) with the specified dimensions and alignment.
lv_obj_t *makeButtonSymbol(lv_obj_t *parent, const std::string &symbol, const int32_t width, const int32_t height,
                           bool checkable) {
  lv_obj_t *btn = lv_btn_create(parent);
  lv_obj_set_size(btn, 40, 40);

  lv_obj_t *eye_lbl = lv_label_create(btn);
  lv_label_set_text(eye_lbl, symbol.c_str());
  lv_obj_center(eye_lbl);

  if (checkable) {
    lv_obj_set_checkable(btn, true);
  }
  return btn;
}

// Creates a full-width LVGL keyboard widget attached to parent.
lv_obj_t *makeKeyboard(lv_obj_t *parent) {
  lv_obj_t *keyboard = lv_keyboard_create(parent);
  lv_obj_set_hidden(keyboard, true);
  lv_obj_set_size(keyboard, lv_display_get_horizontal_resolution(NULL), lv_display_get_vertical_resolution(NULL) / 3);
  lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
  return keyboard;
}

// lv_obj_t *makeTabView(lv_obj_t *parent, lv_align_t align, int x_ofs, int y_ofs, int width, int height) {
//   lv_obj_t *tabview = lv_tabview_create(parent, LV_DIR_TOP, 40);
//   lv_obj_set_size(tabview, width, height);
//   lv_obj_align(tabview, align, x_ofs, y_ofs);
//   return tabview;
// }

} // namespace display