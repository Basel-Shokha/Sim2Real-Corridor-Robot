#pragma once
#include "FreeRTOS.h"
inline QueueHandle_t xQueueCreate(int, int) { return 0; } inline int xQueueSend(QueueHandle_t, const void*, int) { return 1; }
inline int xQueueReceive(QueueHandle_t, void*, int) { return 0; }
inline int uxQueueMessagesWaiting(QueueHandle_t) { return 0; }
