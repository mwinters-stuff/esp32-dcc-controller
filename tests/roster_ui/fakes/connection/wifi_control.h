#pragma once

#include "DCCEXLoco.h"
#include <memory>

class DCCEXProtocol {
public:
  bool receivedRoster() const { return true; }
};

namespace utilities {
class WifiControl {
public:
  static std::shared_ptr<WifiControl> instance() {
    static auto instance = std::make_shared<WifiControl>();
    return instance;
  }
  std::shared_ptr<DCCEXProtocol> dccProtocol() { return protocol_; }
  bool requestLocoUpdate(int) { return true; }
  bool setLocoThrottle(int address, int, Direction) {
    lastThrottleAddress = address;
    return true;
  }
  bool stopLoco(int) { return true; }
  bool setLocoFunction(int, int, bool) { return true; }

  int lastThrottleAddress = -1;

private:
  std::shared_ptr<DCCEXProtocol> protocol_ = std::make_shared<DCCEXProtocol>();
};
} // namespace utilities
