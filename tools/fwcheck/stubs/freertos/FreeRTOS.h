#pragma once
#include <cstdint>
typedef int portMUX_TYPE; typedef uint32_t TickType_t; typedef int BaseType_t; typedef void* TaskHandle_t; typedef void* QueueHandle_t;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) (void)(m)
#define portEXIT_CRITICAL(m) (void)(m)
#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(x) (x)
#define portTICK_PERIOD_MS 1
