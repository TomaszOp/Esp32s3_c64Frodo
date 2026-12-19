#pragma once
typedef int TickType_t;
#define pdMS_TO_TICKS(x) (x)
#define portMAX_DELAY 0x7fffffff
void vTaskDelay(int);
