#pragma once
#include "FreeRTOS.h"

using QueueHandle_t = void *;
inline int xQueueSend(QueueHandle_t, const void *, int) { return 0; }
inline int xQueueReceive(QueueHandle_t, void *, int) { return 0; }
