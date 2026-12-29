#pragma once
#include "esp_err.h"
#include "esp_event_base.h"
#include "freertos/idf_additions.h"
#include <cstdint>
#include <memory>

#include <esp_wifi.h>
#include <map>
#include <mdns.h>
#include <string>
#include <vector>

namespace utilities {

class WifiHandler;
typedef struct {
  char ssid[33];
  char password[65];
  std::shared_ptr<WifiHandler> wifiHandler;
} wifi_credentials_t;

struct WithrottleDevice {
  std::string instance;
  std::string hostname;
  std::string ip;
  uint16_t port = 0;
  std::map<std::string, std::string> txt;
};

struct ReshowScreenData {
  std::string status;
  std::string subtitle;
};

class WifiHandler : public std::enable_shared_from_this<WifiHandler> {
public:
  static std::shared_ptr<WifiHandler> instance() {
    static std::shared_ptr<WifiHandler> s;
    if (!s)
      s.reset(new WifiHandler());
    return s;
  }

  ~WifiHandler() = default;

  WifiHandler(const WifiHandler &) = delete;
  WifiHandler &operator=(const WifiHandler &) = delete;

  void init_wifi();
  void wifi_event_group_init();

  esp_err_t saveConfiguration();
  void loadAndConnect();

  static void wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data);

  static EventGroupHandle_t wifi_event_group;

  void WifiConnectTask(void *pvParameter);
  void WifiConnectManualTask(void *pvParameter);
  void create_wifi_connect_task(const char *ssid, const char *password, bool manualConnect = false);

  std::shared_ptr<wifi_credentials_t> creds;
  void noConnectionSaved();

  bool isConnected();
  void setAutoReconnectEnabled(bool enabled);
  bool autoReconnectEnabled() const;

  std::string getIpAddress() const;

  void searchMdnsWithrottle();
  void handleMdnsResults(mdns_result_t *results);
  void addWithrottleDeviceFromResult(mdns_result_t *r);
  std::vector<WithrottleDevice> getWithrottleDevices() const;
  void startMdnsSearchLoop();
  void stopMdnsSearchLoop();

private:
  static std::vector<WithrottleDevice> withrottle_devices;
  bool connected = false;
  bool manualConnectInProgress = false;
  bool autoReconnectEnabled_ = true;

  void logMDNSResult(WithrottleDevice &r);

protected:
  WifiHandler() = default;
};

} // namespace utilities