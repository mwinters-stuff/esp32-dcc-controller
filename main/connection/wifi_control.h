#pragma once

#include "DCCEXLoco.h"
#include "lwip/err.h"
#include <cstdint>
#include <string>
#include <DCCEXProtocol.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <lwip/tcp.h>

#include <atomic>
#include <memory>

#include "dcc_delegate.h"
#include "wifi_connection.h"

namespace utilities {

class WifiControl {
private:
  std::shared_ptr<DCCEXProtocol> dccExProtocol;
  DCCEXProtocolDelegateImpl dccDelegate;
  TCPSocketStream *stream = nullptr;
  LoggingStream *logStream = nullptr;
  uint8_t *ip_address;

  // Private constructor to prevent instantiation from outside
  // This ensures that the class can only be instantiated through the
  // initInstance method and provides a single instance of WifiControl
  // throughout the application. This is a common pattern for implementing the
  // Singleton design pattern in C++.
  explicit WifiControl(const WifiControl &) = delete;
  WifiControl &operator=(const WifiControl &) = delete;
  WifiControl();

public:
  enum connection_state {
    NOT_CONNECTED,
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
  };
  virtual ~WifiControl() {};

  static std::shared_ptr<WifiControl> instance() {
    static std::shared_ptr<WifiControl> s;
    if (!s)
      s.reset(new WifiControl());
    return s;
  }
  void init();
  bool connect();
  connection_state connectionState() const { return currentConnectionState.load(); }

  void failError(err_t err);
  void connectToServer(const char *server_ip, uint16_t port);
  void loop();
  void startConnectToServer(const char *server_ip, uint16_t port);
  void disconnect();
  bool setTurnoutThrown(int turnoutId, bool thrown);
  bool startRoute(int routeId);
  bool setRoutesPaused(bool paused);
  bool rotateTurntableToIndex(int turntableId, int indexId);
  bool sendTurntableReverseCommand(int turntableId);
  bool setLocoThrottle(int address, int speed, Direction direction);
  bool stopLoco(int address);
  bool setLocoFunction(int address, int function, bool on);
  bool requestLocoUpdate(int address);

  std::shared_ptr<DCCEXProtocol> dccProtocol() { return dccExProtocol; };

  std::string activeServerIp() const { return activeServerIp_; }
  uint16_t activeServerPort() const { return activeServerPort_; }
  bool hasActiveEndpoint() const { return !activeServerIp_.empty() && activeServerPort_ != 0; }
  void clearActiveEndpoint();

private:
  static err_t tcp_connected_callback(void *arg, struct tcp_pcb *tpcb, err_t err);
  static void tcp_connect_err_callback(void *arg, err_t err);
  std::atomic<connection_state> currentConnectionState{NOT_CONNECTED};
  uint64_t lastGetListsMs = 0;
  volatile bool connectCallbackDone_ = false;
  volatile bool connectCallbackSuccess_ = false;
  volatile err_t connectCallbackErr_ = ERR_OK;
  SemaphoreHandle_t stateMutex_ = nullptr;
  std::atomic<int> pendingLocoUpdateAddress_{-1};
  std::atomic<int> pendingThrottleAddress_{-1};
  std::atomic<int> pendingThrottleSpeed_{0};
  std::atomic<int> pendingThrottleDirection_{0};
  std::atomic<bool> pendingThrottleValid_{false};
  std::atomic<int> pendingStopAddress_{-1};

  std::string activeServerIp_;
  uint16_t activeServerPort_ = 0;

  struct ConnectTaskArgs {
    WifiControl *self;
    std::string server_ip;
    uint16_t port;
  };
  static void connect_task(void *arg);
};
}; // namespace utilities

