/**
 * @file Screen.cpp
 * @brief Base Screen class implementation.
 *
 * Provides the shared content area below the connection status bar.
 */
#include "Screen.h"
#include "StatusBar.h"
#include "include/lvgl/core/lv_obj_tree.h"
#include <memory>

namespace display {

void Screen::showScreen(std::weak_ptr<Screen> parentScreen) {
  lvObj_ = statusBarContent();
  lv_obj_clean(lvObj_);

  if (!parentScreen.expired()) {
    parentScreen_ = parentScreen;
  }

  show(lvObj_, parentScreen);
}

} // namespace display