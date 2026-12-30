#pragma once

#include <cstdint>
#include <memory>

namespace utilities {
class RotaryEncoder {
public:
  using RotateCallback = void (*)(int32_t, void *);
  using ClickCallback = void (*)(void *);

  static std::shared_ptr<RotaryEncoder> instance() {
    static auto encoder = std::make_shared<RotaryEncoder>();
    return encoder;
  }
  void setCallbacks(RotateCallback rotate, ClickCallback, ClickCallback, void *data, ClickCallback) {
    rotate_ = rotate;
    data_ = data;
  }
  void clearCallbacks(void *) {
    rotate_ = nullptr;
    data_ = nullptr;
  }
  void rotate(int32_t delta) {
    if (rotate_) {
      rotate_(delta, data_);
    }
  }

private:
  RotateCallback rotate_ = nullptr;
  void *data_ = nullptr;
};
} // namespace utilities
