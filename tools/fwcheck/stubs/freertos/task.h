#pragma once
#include "FreeRTOS.h"
inline void vTaskDelay(int) {} inline TickType_t xTaskGetTickCount() { return 0; } inline void vTaskDelayUntil(TickType_t*, TickType_t) {}
inline void xTaskCreatePinnedToCore(void (*)(void*), const char*, int, void*, int, TaskHandle_t*, int) {}
