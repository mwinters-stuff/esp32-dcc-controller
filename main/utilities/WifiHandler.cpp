/**
 * @file WifiHandler.cpp
 * @brief WiFi connection management and mDNS WiThrottle server discovery.
 *
 * Initialises the ESP32 WiFi station, connects using saved or manually entered
 * credentials and publishes lv_msg events for connection state changes. Also
 * runs a periodic mDNS query loop that discovers WiThrottle services on the
 * local network and maintains the withrottle_devices list.
 */
#include "WifiHandler.h"
#include "definitions.h"
#include "ui/lv_msg.h"
#include "utilities/ScreenshotHttp.h"
#include <esp_event.h>
#include <esp_log.h>
#include <esp_netif.h>
#include <freertos/event_groups.h>
#include <lvgl.h>
#include <lwip/inet.h>
#include <map>
#include <mdns.h>
#include <memory>
#include <nvs_flash.h>
#include <nvs_handle.hpp>
#include <string>
#include <vector>

#define MDNS_TIMEOUT 5000
#define MDNS_QUERY_TIMEOUT 3000
#define MDNS_MAX_RESULTS 10

// Short-lived FreeRTOS task that calls WifiHandler::WifiConnectTask and then
// deletes itself.
static void wifi_connect_task(void *pvParameter) {
  std::unique_ptr<utilities::wifi_credentials_t> creds(static_cast<utilities::wifi_credentials_t *>(pvParameter));
  creds->wifiHandler->WifiConnectTask(creds.get());
}

// Short-lived FreeRTOS task that calls WifiHandler::WifiConnectManualTask and
// then deletes itself.
static void wifi_connect_manual_task(void *pvParameter) {
  std::unique_ptr<utilities::wifi_credentials_t> creds(static_cast<utilities::wifi_credentials_t *>(pvParameter));
  creds->wifiHandler->WifiConnectManualTask(creds.get());
}

namespace utilities {
static const char *TAG = "WifiHandler";

EventGroupHandle_t WifiHandler::wifi_event_group;

// --- New static variables used by the continuous mdns task (file-local) ---
static volatile bool s_mdns_search_running = false;
static TaskHandle_t s_mdns_search_task = nullptr;

// Storage for discovered devices
std::vector<WithrottleDevice> WifiHandler::withrottle_devices;

// Initialises the esp_netif stack, creates the STA interface and configures
// the WiFi driver with the project's default settings.
void WifiHandler::init_wifi() {
  ESP_LOGI(TAG, "Initializing WiFi");
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_sta();

  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

  wifi_event_group_init();

  loadAndConnect();
}

// esp_event_loop callback: handles WIFI_EVENT_STA_DISCONNECTED,
// WIFI_EVENT_STA_CONNECTED and IP_EVENT_STA_GOT_IP to set the connected flag,
// publish lv_msg events and update the IP address string.
void WifiHandler::wifi_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data) {
  WifiHandler *self = static_cast<WifiHandler *>(arg);

  ESP_LOGI(TAG, "WifiEventHandler: event_base=%s, event_id=%d", event_base, event_id);
  if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
    ESP_LOGI(TAG, "WifiEventHandler: WIFI_EVENT_STA_DISCONNECTED");
    self->connected = false;
    xEventGroupSetBits(wifi_event_group, WIFI_FAIL_BIT);
    stopScreenshotHttpServer();

    if (self->manualConnectInProgress) {
      ESP_LOGI(TAG, "Manual connect in progress, skipping disconnect handling");
      lv_async_call_safe(
          [](void *arg) {
            auto payload =
                new utilities::ReshowScreenData{"Connection Failed", "Please check your password and try again."};
            lv_msg_send(MSG_RESHOW_WIFI_CONNECT_SCREEN, payload);
            delete payload; // Clean up heap-allocated payload after use
          },
          self);
    } else if (self->autoReconnectEnabled_) {
      const esp_err_t reconnectErr = esp_wifi_connect();
      if (reconnectErr == ESP_OK) {
        ESP_LOGI(TAG, "Requested WiFi reconnect after disconnect");
      } else if (reconnectErr == ESP_ERR_WIFI_CONN || reconnectErr == ESP_ERR_WIFI_STATE) {
        ESP_LOGI(TAG, "WiFi reconnect already in progress");
      } else {
        ESP_LOGE(TAG, "Failed to request WiFi reconnect: %s", esp_err_to_name(reconnectErr));
      }
    } else {
      ESP_LOGI(TAG, "Auto reconnect disabled; leaving WiFi disconnected");
    }
  } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
    ESP_LOGI(TAG, "WifiEventHandler: IP_EVENT_STA_GOT_IP");
    self->connected = true;
    xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
    startScreenshotHttpServer();

    const std::string ip = self->getIpAddress();
    if (!ip.empty()) {
      ESP_LOGI(TAG, "Screenshot URL: http://%s:8080/screenshot_latest.ppm", ip.c_str());
    }

    lv_async_call_safe(
        [](void *) {
          lv_msg_send(MSG_WIFI_CONNECTED, NULL);
        },
        nullptr);
  }
}

// Creates the FreeRTOS event group used to signal WiFi connect/fail events
// and registers the wifi_event_handler for all relevant events.
void WifiHandler::wifi_event_group_init() {
  ESP_LOGI(TAG, "Initializing WiFi event group");
  wifi_event_group = xEventGroupCreate();
  ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, this));
  ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, this));
}

esp_err_t WifiHandler::saveConfiguration() {
  esp_err_t err;
  if (!creds) {
    ESP_LOGI(TAG, "creds is null");
    return ESP_FAIL;
  }

  std::unique_ptr<nvs::NVSHandle> handle = nvs::open_nvs_handle(NVS_NAMESPACE_WIFI, NVS_READWRITE, &err);

  if (err != ESP_OK) {
    ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
    return err;
  }

  err = handle->set_string(NVS_WIFI_SSID, creds->ssid);
  if (err != ESP_OK) {
    return err;
  }

  err = handle->set_string(NVS_WIFI_PWD, creds->password);
  if (err != ESP_OK) {
    return err;
  }

  err = handle->commit();
  if (err != ESP_OK) {
    return err;
  }

  return ESP_OK;
}

// Reads saved SSID/password from NVS and starts a connection task. If no
// credentials are saved, calls noConnectionSaved().
void WifiHandler::loadAndConnect() {
  esp_err_t err;

  std::unique_ptr<nvs::NVSHandle> handle = nvs::open_nvs_handle(NVS_NAMESPACE_WIFI, NVS_READONLY, &err);
  creds = std::make_shared<wifi_credentials_t>();
  creds->wifiHandler = shared_from_this();

  if (err != ESP_OK) {
    ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
    noConnectionSaved();
    return;
  }

  err = handle->get_string(NVS_WIFI_SSID, creds->ssid, sizeof(creds->ssid));
  if (err != ESP_OK) {
    noConnectionSaved();
    return;
  }

  err = handle->get_string(NVS_WIFI_PWD, creds->password, sizeof(creds->password));
  if (err != ESP_OK) {
    noConnectionSaved();
    return;
  }

  auto *taskCreds = new wifi_credentials_t(*creds);
  BaseType_t taskCreated =
      xTaskCreate(&::wifi_connect_task, "wifi_connect_task", 4096, taskCreds, tskIDLE_PRIORITY, nullptr);
  if (taskCreated != pdPASS) {
    delete taskCreds;
    ESP_LOGE(TAG, "Failed to create wifi_connect_task");
    noConnectionSaved();
  }
}

// Called when no saved WiFi credentials exist; publishes MSG_WIFI_NOT_SAVED.
void WifiHandler::noConnectionSaved() {
  lv_async_call_safe(
      [](void *) {
        lv_msg_send(MSG_WIFI_NOT_SAVED, NULL);
      },
      nullptr);
}

// FreeRTOS task body for automatic re-connection attempts using saved
// credentials. Retries up to a fixed limit before publishing MSG_WIFI_FAILED.
void WifiHandler::WifiConnectTask(void *pvParameter) {
  manualConnectInProgress = false;
  stopMdnsSearchLoop();
  // dont show disconnect popup if we were connected.
  connected = false;
  wifi_credentials_t *creds = (wifi_credentials_t *)pvParameter;

  ESP_LOGI(TAG, "Connecting to SSID: %s", creds->ssid);

  wifi_config_t wifi_config = {};
  strncpy((char *)wifi_config.sta.ssid, creds->ssid, sizeof(wifi_config.sta.ssid));
  strncpy((char *)wifi_config.sta.password, creds->password, sizeof(wifi_config.sta.password));

  ESP_ERROR_CHECK(esp_wifi_stop());
  vTaskDelay(pdMS_TO_TICKS(100));

  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
  ESP_ERROR_CHECK(esp_wifi_start());
  vTaskDelay(pdMS_TO_TICKS(100));

  // Start connection
  esp_err_t err = esp_wifi_connect();
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "wifi connect failed: %s", esp_err_to_name(err));
    lv_async_call_safe(
        [](void *arg) {
          WifiFailedPayload payload{WifiFailedSource::ConnectAttempt, false};
          lv_msg_send(MSG_WIFI_FAILED, &payload);
        },
        nullptr);
    vTaskDelete(NULL);
    return;
  }

  // Wait for result via events
  // Optional: timeout (e.g., 10s)
  EventBits_t bits =
      xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdTRUE, pdFALSE, pdMS_TO_TICKS(10000));

  connected = bits & WIFI_CONNECTED_BIT;

  vTaskDelete(NULL);
}

// FreeRTOS task body for a manual connection attempt (user-supplied SSID +
// password). On success saves credentials to NVS; on failure fires
// MSG_WIFI_CONNECTION_FAILED.
void WifiHandler::WifiConnectManualTask(void *pvParameter) {
  manualConnectInProgress = true;
  stopMdnsSearchLoop();
  // dont show disconnect popup if we were connected.
  connected = false;
  wifi_credentials_t *creds = (wifi_credentials_t *)pvParameter;

  ESP_LOGI(TAG, "Manually Connecting to SSID: %s", creds->ssid);

  wifi_config_t wifi_config = {};
  strncpy((char *)wifi_config.sta.ssid, creds->ssid, sizeof(wifi_config.sta.ssid));
  strncpy((char *)wifi_config.sta.password, creds->password, sizeof(wifi_config.sta.password));

  ESP_ERROR_CHECK(esp_wifi_stop());
  vTaskDelay(pdMS_TO_TICKS(100));

  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
  ESP_ERROR_CHECK(esp_wifi_start());
  vTaskDelay(pdMS_TO_TICKS(100));

  // Start connection
  esp_err_t err = esp_wifi_connect();
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "wifi connect failed: %s", esp_err_to_name(err));
    lv_async_call_safe(
        [](void *arg) {
          auto payload =
              new utilities::ReshowScreenData{"Connection Failed", "Please check your password and try again."};
          lv_msg_send(MSG_RESHOW_WIFI_CONNECT_SCREEN, payload);
          delete payload; // Clean up heap-allocated payload after use
        },
        this);
    vTaskDelete(NULL);
    return;
  }

  // Wait for result via events
  // Optional: timeout (e.g., 10s)
  EventBits_t bits =
      xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdTRUE, pdFALSE, pdMS_TO_TICKS(10000));

  connected = bits & WIFI_CONNECTED_BIT;

  vTaskDelete(NULL);
}

// Spawns either WifiConnectTask or WifiConnectManualTask depending on
// manualConnect, passing ssid and password.
void WifiHandler::create_wifi_connect_task(const char *ssid, const char *password, bool manualConnect) {
  creds = std::make_shared<utilities::wifi_credentials_t>();
  strncpy(creds->ssid, ssid, sizeof(creds->ssid));
  strncpy(creds->password, password, sizeof(creds->password));
  creds->wifiHandler = shared_from_this();

  manualConnectInProgress = manualConnect;
  auto *taskCreds = new wifi_credentials_t(*creds);
  BaseType_t taskCreated = xTaskCreate(manualConnect ? &wifi_connect_manual_task : &::wifi_connect_task,
                                       "wifi_connect_task", 4096, taskCreds, tskIDLE_PRIORITY, nullptr);
  if (taskCreated != pdPASS) {
    delete taskCreds;
    ESP_LOGE(TAG, "Failed to create wifi connect task");
  }
}

// Returns true if an IP address has been assigned to the STA interface.
bool WifiHandler::isConnected() { return connected; }

void WifiHandler::setAutoReconnectEnabled(bool enabled) {
  if (autoReconnectEnabled_ == enabled) {
    return;
  }
  autoReconnectEnabled_ = enabled;
  ESP_LOGI(TAG, "WiFi auto reconnect %s", enabled ? "enabled" : "disabled");
}

bool WifiHandler::autoReconnectEnabled() const { return autoReconnectEnabled_; }

// Returns the current IPv4 address as a dotted-decimal string, or an empty
// string if not connected.
std::string WifiHandler::getIpAddress() const {
  // If your class stores esp_netif_t* station_netif, use that instead of getting by key.
  esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (!netif)
    return {};

  esp_netif_ip_info_t ip_info;
  if (esp_netif_get_ip_info(netif, &ip_info) == ESP_OK) {
    char buf[16];
    const ip4_addr_t *ip4 = reinterpret_cast<const ip4_addr_t *>(&ip_info.ip);
    ip4addr_ntoa_r(ip4, buf, sizeof(buf));
    return std::string(buf);
  }
  return {};
}

// New: start an mDNS search for _withrottle and populate withrottle_devices
// Runs a single synchronous mDNS query for "_withrottle._tcp" services and
// populates withrottle_devices with the results.
void WifiHandler::searchMdnsWithrottle() {
  ESP_LOGI(TAG, "Starting mDNS search for service '_withrottle'");
  // mdns_init() is called once in startMdnsSearchLoop(). Calling it again here
  // returns ESP_ERR_INVALID_STATE, which would abort via ESP_ERROR_CHECK.

  // Query for PTR records of the service; service string usually includes proto, e.g. "_withrottle._tcp".
  const char *service = "_withrottle";
  mdns_result_t *results = nullptr;
  esp_err_t err = mdns_query_ptr(service, "_tcp", 3000, 10, &results);

  if (err != ESP_OK) {
    ESP_LOGE(TAG, "mdns_query_ptr('%s') failed: %s", service, esp_err_to_name(err));
    return;
  }

  handleMdnsResults(results);
  mdns_query_results_free(results);
}

// Background task entry used for continuous searching.
// FreeRTOS task body: periodically calls searchMdnsWithrottle() and publishes
// MSG_MDNS_SEARCH_UPDATED until the stop flag is set.
static void mdns_search_task_fn(void *arg) {
  struct TaskParams {
    WifiHandler *self;
    uint32_t interval_ms;
    uint32_t query_timeout_ms;
    size_t max_results;
  };

  TaskParams *p = static_cast<TaskParams *>(arg);
  WifiHandler *self = p->self;
  uint32_t interval = p->interval_ms;

  // ESP_LOGI(TAG, "mDNS search loop started with interval=%u ms, query_timeout=%u ms, max_results=%u", interval,
  // qtimeout,
  //          (unsigned)maxr);

  // loop until stopped
  while (s_mdns_search_running) {
    self->searchMdnsWithrottle();
    // wait interval while allowing task to be cancelled
    for (uint32_t waited = 0; waited < interval && s_mdns_search_running; waited += 200) {
      vTaskDelay(pdMS_TO_TICKS(200));
    }
    // if (s_mdns_search_running)
    //   ESP_LOGI(TAG, "mDNS search again");
  }

  // ESP_LOGI(TAG, "mDNS search task exiting 1");
  // cleanup
  s_mdns_search_task = nullptr;
  free(p);
  vTaskDelete(nullptr);
  // ESP_LOGI(TAG, "mDNS search task exiting 2");
}

// Start continuous mDNS search loop. Safe to call repeatedly.
// Starts the mDNS discovery loop task if it is not already running.
void WifiHandler::startMdnsSearchLoop() {
  if (s_mdns_search_running) {
    ESP_LOGI(TAG, "mDNS search loop already running");
    return;
  }

  // Initialize mdns once; calling mdns_init multiple times returns error
  esp_err_t err = mdns_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    ESP_LOGE(TAG, "mdns_init failed: %s", esp_err_to_name(err));
    // still proceed — mdns may be unavailable
  }

  s_mdns_search_running = true;

  // allocate params for task
  struct TaskParams {
    WifiHandler *self;
    uint32_t interval_ms;
    uint32_t query_timeout_ms;
    size_t max_results;
  };

  TaskParams *p = (TaskParams *)malloc(sizeof(TaskParams));
  p->self = this;
  p->interval_ms = MDNS_TIMEOUT;
  p->query_timeout_ms = MDNS_QUERY_TIMEOUT;
  p->max_results = MDNS_MAX_RESULTS;

  BaseType_t ok = xTaskCreate(&mdns_search_task_fn, "mdns_search", 6144, p, tskIDLE_PRIORITY + 1, &s_mdns_search_task);
  if (ok != pdPASS) {
    ESP_LOGE(TAG, "Failed to create mdns_search task");
    s_mdns_search_running = false;
    free(p);
  }
}

// Stop the continuous mDNS search loop.
// Signals the mDNS task to stop and blocks until it exits.
void WifiHandler::stopMdnsSearchLoop() {
  ESP_LOGI(TAG, "Stopping mDNS search loop");
  if (!s_mdns_search_running)
    return;

  s_mdns_search_running = false;

  // wait briefly for task to exit
  const TickType_t deadline = xTaskGetTickCount() + pdMS_TO_TICKS(MDNS_TIMEOUT);
  while (s_mdns_search_task != nullptr && xTaskGetTickCount() < deadline) {
    vTaskDelay(pdMS_TO_TICKS(50));
  }

  if (s_mdns_search_task != nullptr) {
    ESP_LOGW(TAG, "mdns search task did not stop in time");
  } else {
    ESP_LOGI(TAG, "mdns search loop stopped");
  }
}

// New: parse a linked list of mdns_result_t and add devices to the list
// Iterates over raw mdns_result_t records and calls addWithrottleDeviceFromResult
// for each one, then frees the result list.
void WifiHandler::handleMdnsResults(mdns_result_t *results) {
  for (mdns_result_t *r = results; r != nullptr; r = r->next) {
    addWithrottleDeviceFromResult(r);
  }

  // ESP_LOGI(TAG, "mDNS: found %u _withrottle device(s)", (unsigned)withrottle_devices.size());
}

// Logs a discovered WiThrottle device's hostname, IP and port.
void WifiHandler::logMDNSResult(WithrottleDevice &dev) {
  ESP_LOGI(TAG, "MDNS Instance: %s", dev.instance.c_str());
  ESP_LOGI(TAG, "MDNS Hostname: %s", dev.hostname.c_str());
  ESP_LOGI(TAG, "MDNS IP Address: %s:%d", dev.ip.c_str(), dev.port);
  for (auto &txt : dev.txt) {
    ESP_LOGI(TAG, "MDNS TXT: %s = %s", txt.first.c_str(), txt.second.c_str());
  }
}

// New: convert a single mdns_result_t into a WithrottleDevice and append to list
// Extracts hostname, IP address, port and instance name from a single
// mdns_result_t record and upserts it into withrottle_devices.
void WifiHandler::addWithrottleDeviceFromResult(mdns_result_t *r) {
  if (!r)
    return;

  WithrottleDevice dev;

  if (r->instance_name)
    dev.instance = r->instance_name;
  if (r->hostname)
    dev.hostname = r->hostname;

  // port
  dev.port = r->port;

  // IP (IPv4)
  if (r->addr && r->addr->addr.type == IPADDR_TYPE_V4) {
    esp_ip4_addr_t ipaddr = r->addr->addr.u_addr.ip4;
    dev.ip = std::to_string(esp_ip4_addr1_16(&ipaddr)) + '.' + std::to_string(esp_ip4_addr2_16(&ipaddr)) + '.' +
             std::to_string(esp_ip4_addr3_16(&ipaddr)) + '.' + std::to_string(esp_ip4_addr4_16(&ipaddr));
  } else if (r->addr && r->addr->addr.type == IPADDR_TYPE_V6) {
    dev.ip = "<ipv6>";
  }

  // TXT items
  for (size_t i = 0; i < r->txt_count; ++i) {
    if (r->txt && r->txt[i].key) {
      std::string key = r->txt[i].key;
      std::string value = r->txt[i].value ? r->txt[i].value : "";
      dev.txt.emplace(key, value);
    }
  }

  // Ensure only unique hosts are kept: match by hostname (prefer) or IP.
  for (auto &existing : withrottle_devices) {
    if (!dev.ip.empty() && !existing.ip.empty() && dev.ip == existing.ip) {
      if (dev.instance != existing.instance || dev.port != existing.port || dev.hostname != existing.hostname) {
        ESP_LOGI(TAG, "mDNS: IP match but different values, updating existing device (ip): %s", existing.ip.c_str());
        logMDNSResult(dev);
        // update existing entry (IP match)
        existing.instance = dev.instance;
        existing.port = dev.port;
        existing.hostname = dev.hostname;
        existing.txt = dev.txt;
        lv_async_call_safe(
            [](void *) {
              lv_msg_send(MSG_MDNS_DEVICE_CHANGED, NULL);
            },
            nullptr);
      }
      return;
    }
  }

  // not found => append
  ESP_LOGI(TAG, "mDNS: adding new device (ip): %s", dev.ip.c_str());
  logMDNSResult(dev);
  withrottle_devices.push_back(std::move(dev));
  lv_async_call_safe(
      [](void *) {
        lv_msg_send(MSG_MDNS_DEVICE_ADDED, NULL);
      },
      nullptr);
}

// New: getter for the discovered devices
// Returns a copy of the current withrottle_devices list.
std::vector<WithrottleDevice> WifiHandler::getWithrottleDevices() const { return withrottle_devices; }
} // namespace utilities
