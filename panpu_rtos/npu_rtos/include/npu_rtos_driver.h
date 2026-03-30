#ifndef NPU_RTOS_DRIVER_H
#define NPU_RTOS_DRIVER_H

#include "npu_rtos_debug.h"
#include "npu_rtos_hal.h"
#include "npu_rtos_mem.h"
#include "npu_rtos_types.h"

/* 调度任务和队列资源的驱动初始化参数。 */
typedef struct {
  uint32_t core_count;
  UBaseType_t submit_queue_len;
  UBaseType_t result_queue_len;
  UBaseType_t scheduler_task_priority;
  uint16_t scheduler_task_stack_words;
  npu_mem_config_t mem_cfg;
} npu_driver_config_t;

/* 驱动生命周期接口。 */
int npu_rtos_driver_init(const npu_driver_config_t *cfg);
void npu_rtos_driver_deinit(void);

/* 图执行器使用的任务提交与等待接口。 */
int npu_rtos_submit_task(const npu_operator_task_t *task, TickType_t timeout);
int npu_rtos_wait_result(npu_task_result_t *result, TickType_t timeout);
int npu_rtos_try_get_result(npu_task_result_t *result);

/* 基于 RTOS 内存池的缓冲区分配封装。 */
int npu_rtos_create_buffer(size_t size, npu_buffer_t *out);
int npu_rtos_release_buffer(uint64_t dma_addr);

/* 调试事件读取封装接口。 */
size_t npu_rtos_fetch_debug(npu_debug_event_t *out, size_t max_count);

/* ISR 到调度器的完成通知桥接接口。 */
void npu_rtos_notify_core_done_from_isr(uint32_t core_id,
                                        BaseType_t *pxHigherPriorityTaskWoken);

#endif /* NPU_RTOS_DRIVER_H */
