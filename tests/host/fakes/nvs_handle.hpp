#pragma once

#include "esp_err.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>

enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };

namespace fake_nvs {
inline std::map<std::string, uint16_t> values;
inline esp_err_t open_error = ESP_OK;
inline esp_err_t set_error = ESP_OK;
inline esp_err_t commit_error = ESP_OK;
inline std::string failing_key;
inline std::string opened_namespace;
inline nvs_open_mode_t opened_mode = NVS_READONLY;
inline int set_calls = 0;
inline int commit_calls = 0;

inline void reset() {
  values.clear();
  open_error = ESP_OK;
  set_error = ESP_OK;
  commit_error = ESP_OK;
  failing_key.clear();
  opened_namespace.clear();
  opened_mode = NVS_READONLY;
  set_calls = 0;
  commit_calls = 0;
}
} // namespace fake_nvs

namespace nvs {
class NVSHandle {
public:
  esp_err_t get_item(const char *key, uint16_t &value) {
    const auto it = fake_nvs::values.find(key);
    if (it == fake_nvs::values.end()) {
      return ESP_ERR_NVS_NOT_FOUND;
    }
    value = it->second;
    return ESP_OK;
  }

  esp_err_t set_item(const char *key, uint16_t value) {
    ++fake_nvs::set_calls;
    if (fake_nvs::set_error != ESP_OK && fake_nvs::failing_key == key) {
      return fake_nvs::set_error;
    }
    pending_[key] = value;
    return ESP_OK;
  }

  esp_err_t commit() {
    ++fake_nvs::commit_calls;
    if (fake_nvs::commit_error != ESP_OK) {
      return fake_nvs::commit_error;
    }
    for (const auto &item : pending_) {
      fake_nvs::values[item.first] = item.second;
    }
    return ESP_OK;
  }

private:
  std::map<std::string, uint16_t> pending_;
};

inline std::unique_ptr<NVSHandle> open_nvs_handle(const char *name, nvs_open_mode_t mode, esp_err_t *error) {
  fake_nvs::opened_namespace = name;
  fake_nvs::opened_mode = mode;
  *error = fake_nvs::open_error;
  if (*error != ESP_OK) {
    return nullptr;
  }
  return std::make_unique<NVSHandle>();
}
} // namespace nvs
