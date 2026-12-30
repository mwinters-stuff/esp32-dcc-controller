#pragma once

#include <cstddef>
#include <vector>

enum Direction { Reverse, Forward };
enum class LocoSource { LocoSourceRoster };

class Loco {
public:
  explicit Loco(int address) : address_(address) {}

  static inline std::vector<Loco *> roster;
  static Loco *getFirst() { return roster.empty() ? nullptr : roster.front(); }
  static Loco *getByAddress(int address) {
    for (auto *loco : roster) {
      if (loco->address_ == address) {
        return loco;
      }
    }
    return nullptr;
  }

  Loco *getNext() {
    for (std::size_t i = 0; i + 1 < roster.size(); ++i) {
      if (roster[i] == this) {
        return roster[i + 1];
      }
    }
    return nullptr;
  }
  LocoSource getSource() const { return LocoSource::LocoSourceRoster; }
  int getAddress() const { return address_; }
  const char *getName() const { return "Test locomotive"; }
  int getSpeed() const { return speed_; }
  Direction getDirection() const { return direction_; }
  int getFunctionStates() const { return functions_; }
  const char *getFunctionName(int fn) const { return fn < 12 ? "Test" : ""; }
  void setSpeed(int speed) { speed_ = speed; }
  void setDirection(Direction direction) { direction_ = direction; }
  void setFunctionStates(int functions) { functions_ = functions; }

private:
  int address_;
  int speed_ = 12;
  Direction direction_ = Forward;
  int functions_ = 1;
};
