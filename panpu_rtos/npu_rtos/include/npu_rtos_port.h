#ifndef NPU_RTOS_PORT_H
#define NPU_RTOS_PORT_H

/* 本栈使用的 FreeRTOS 内核原语统一包含入口。 */
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef pdMS_TO_US
/* 调试时间戳微秒转换辅助宏。 */
#define pdMS_TO_US(ms) ((uint64_t)(ms) * 1000ULL)
#endif

#endif /* NPU_RTOS_PORT_H */
