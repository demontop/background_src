#include "npu_rtos_debug.h"

#include "npu_rtos_hal.h"

#include <string.h>

/* 用于驱动/流水线追踪的加锁调试环。 */
typedef struct {
  npu_debug_event_t ring[NPU_RTOS_DEBUG_RING_DEPTH];
  size_t write_idx;
  size_t count;
  SemaphoreHandle_t lock;
} npu_debug_ctx_t;

static npu_debug_ctx_t g_dbg;

/* 创建互斥锁并重置调试环状态。 */
int npu_debug_init(void) {
  memset(&g_dbg, 0, sizeof(g_dbg));
  g_dbg.lock = xSemaphoreCreateMutex();
  return (g_dbg.lock != NULL) ? 0 : -1;
}

/* 销毁调试环锁并清空元数据。 */
void npu_debug_deinit(void) {
  if (g_dbg.lock != NULL) {
    vSemaphoreDelete(g_dbg.lock);
    g_dbg.lock = NULL;
  }
  memset(&g_dbg, 0, sizeof(g_dbg));
}

/* 写入一条事件到环中，满时覆盖最旧数据。 */
void npu_debug_push(npu_debug_event_type_t type, uint32_t task_id,
                    uint32_t core_id, uint32_t value0, uint32_t value1) {
  npu_debug_event_t evt;
  size_t idx;

  if (g_dbg.lock == NULL) {
    return;
  }

  evt.timestamp_us = npu_hal_get_time_us();
  evt.type = type;
  evt.task_id = task_id;
  evt.core_id = core_id;
  evt.value0 = value0;
  evt.value1 = value1;

  if (xSemaphoreTake(g_dbg.lock, portMAX_DELAY) != pdTRUE) {
    return;
  }

  idx = g_dbg.write_idx;
  g_dbg.ring[idx] = evt;
  g_dbg.write_idx = (idx + 1U) % NPU_RTOS_DEBUG_RING_DEPTH;
  if (g_dbg.count < NPU_RTOS_DEBUG_RING_DEPTH) {
    g_dbg.count++;
  }

  (void)xSemaphoreGive(g_dbg.lock);
}

/* 按先进先出顺序读取并消费指定上限条数的事件。 */
size_t npu_debug_fetch(npu_debug_event_t *out, size_t max_count) {
  size_t read_count;
  size_t start;
  size_t i;

  if ((out == NULL) || (max_count == 0U) || (g_dbg.lock == NULL)) {
    return 0U;
  }

  if (xSemaphoreTake(g_dbg.lock, portMAX_DELAY) != pdTRUE) {
    return 0U;
  }

  read_count = (max_count < g_dbg.count) ? max_count : g_dbg.count;
  start = (g_dbg.write_idx + NPU_RTOS_DEBUG_RING_DEPTH - g_dbg.count) %
          NPU_RTOS_DEBUG_RING_DEPTH;

  for (i = 0U; i < read_count; i++) {
    out[i] = g_dbg.ring[(start + i) % NPU_RTOS_DEBUG_RING_DEPTH];
  }

  g_dbg.count -= read_count;
  (void)xSemaphoreGive(g_dbg.lock);
  return read_count;
}
