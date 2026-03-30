#ifndef NPU_RTOS_DEBUG_H
#define NPU_RTOS_DEBUG_H

#include "npu_rtos_types.h"

/* 软件侧可追踪的轻量级调试事件类型。 */
typedef enum {
  NPU_DBG_TASK_SUBMIT = 0,
  NPU_DBG_TASK_DISPATCH = 1,
  NPU_DBG_TASK_DONE = 2,
  NPU_DBG_TASK_TIMEOUT = 3,
  NPU_DBG_DMA_COPY = 4,
  NPU_DBG_PIPELINE_IN = 5,
  NPU_DBG_PIPELINE_OUT = 6,
  NPU_DBG_ERROR = 7
} npu_debug_event_type_t;

/* RTOS 调试环中的单条事件样本。 */
typedef struct {
  uint64_t timestamp_us;
  npu_debug_event_type_t type;
  uint32_t task_id;
  uint32_t core_id;
  uint32_t value0;
  uint32_t value1;
} npu_debug_event_t;

/* 调试环生命周期与读写接口。 */
int npu_debug_init(void);
void npu_debug_deinit(void);
void npu_debug_push(npu_debug_event_type_t type, uint32_t task_id,
                    uint32_t core_id, uint32_t value0, uint32_t value1);
size_t npu_debug_fetch(npu_debug_event_t *out, size_t max_count);

#endif /* NPU_RTOS_DEBUG_H */
