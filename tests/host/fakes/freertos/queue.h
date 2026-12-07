#pragma once

#include "FreeRTOS.h"

#include <cstddef>
#include <cstdint>
#include <vector>

struct FakeQueue {
  std::vector<int> errors;
};
using QueueHandle_t = FakeQueue *;

inline QueueHandle_t xQueueCreate(unsigned, size_t) {
  static FakeQueue queue;
  return &queue;
}

inline int xQueueSendToBack(QueueHandle_t queue, const void *item, TickType_t) {
  queue->errors.push_back(*static_cast<const int8_t *>(item));
  return 1;
}
