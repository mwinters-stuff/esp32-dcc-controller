#pragma once

enum Direction { Reverse = 0, Forward = 1 };
enum TrackPower { PowerOff = 0, PowerOn = 1, PowerUnknown = 2 };
enum TrackManagerMode { MAIN, PROG, DC, DCX, NONE };

class Loco {
public:
  explicit Loco(int address) : address_(address) {}
  int getAddress() const { return address_; }
  int getSpeed() const { return speed_; }
  Direction getDirection() const { return direction_; }
  int getFunctionStates() const { return functions_; }
  void setSpeed(int speed) { speed_ = speed; }
  void setDirection(Direction direction) { direction_ = direction; }
  void setFunctionStates(int functions) { functions_ = functions; }
  static Loco *getByAddress(int address) {
    return registered && registered->address_ == address ? registered : nullptr;
  }
  inline static Loco *registered = nullptr;

private:
  int address_;
  int speed_ = 0;
  Direction direction_ = Reverse;
  int functions_ = 0;
};

class DCCEXProtocolDelegate {
public:
  virtual ~DCCEXProtocolDelegate() = default;
  virtual void receivedServerVersion(int, int, int) {}
  virtual void receivedMessage(const char *) {}
  virtual void receivedRosterList() {}
  virtual void receivedTurnoutList() {}
  virtual void receivedRouteList() {}
  virtual void receivedTurntableList() {}
  virtual void receivedLocoUpdate(Loco *) {}
  virtual void receivedLocoBroadcast(int, int, Direction, int) {}
  virtual void receivedTrackPower(TrackPower) {}
  virtual void receivedIndividualTrackPower(TrackPower, int) {}
  virtual void receivedTrackType(char, TrackManagerMode, int) {}
  virtual void receivedTurnoutAction(int, bool) {}
  virtual void receivedTurntableAction(int, int, bool) {}
  virtual void receivedReadLoco(int) {}
  virtual void receivedValidateCV(int, int) {}
  virtual void receivedValidateCVBit(int, int, int) {}
  virtual void receivedWriteLoco(int) {}
  virtual void receivedWriteCV(int, int) {}
  virtual void receivedScreenUpdate(int, int, const char *) {}
};
