#ifndef NPU_RTOS_TYPES_H
#define NPU_RTOS_TYPES_H

#include "npu_rtos_port.h"

/* 编译期上限：核数、依赖数、待处理任务和调试环深度。 */
#define NPU_RTOS_MAX_CORES 4U
#define NPU_RTOS_MAX_DEPENDENCIES 8U
#define NPU_RTOS_MAX_PENDING_TASKS 128U
#define NPU_RTOS_MAX_COMPLETED_TASKS 256U
#define NPU_RTOS_DEBUG_RING_DEPTH 512U
#define NPU_RTOS_MAX_AUTO_FREE 8U

/* 驱动、HAL、用户层统一使用的任务完成状态。 */
typedef enum {
  NPU_TASK_STATUS_DONE = 0,
  NPU_TASK_STATUS_TIMEOUT = 1,
  NPU_TASK_STATUS_HAL_ERROR = 2,
  NPU_TASK_STATUS_BAD_PARAM = 3,
  NPU_TASK_STATUS_OOM = 4,
  NPU_TASK_STATUS_NOT_FOUND = 5
} npu_task_status_t;

/* 提交给 RTOS 调度器的单算子任务描述。 */
typedef struct {
  uint32_t task_id;
  uint32_t core_hint;
  uintptr_t instruction_cpu;
  uint64_t instruction_dma;
  uint64_t image_dma_base;
  size_t instruction_size;
  uintptr_t input_cpu;
  uint64_t input_dma;
  size_t input_size;
  uintptr_t output_cpu;
  uint64_t output_dma;
  size_t output_size;
  uint16_t dependency_count;
  uint32_t dependencies[NPU_RTOS_MAX_DEPENDENCIES];
  uint16_t auto_free_count;
  uint64_t auto_free_dma[NPU_RTOS_MAX_AUTO_FREE];
  uint16_t group;
  TickType_t deadline_ticks;
  void *user_cookie;
} npu_operator_task_t;

/* 返回给应用层的任务执行结果。 */
typedef struct {
  uint32_t task_id;
  uint32_t core_id;
  npu_task_status_t status;
  uintptr_t output_cpu;
  uint64_t output_dma;
  size_t output_size;
  uint64_t start_time_us;
  uint64_t end_time_us;
  uint64_t latency_us;
  void *user_cookie;
} npu_task_result_t;

/* 由 RTOS 内存池管理的通用缓冲区描述。 */
typedef struct {
  void *cpu_addr;
  uint64_t dma_addr;
  size_t size;
} npu_buffer_t;

#endif /* NPU_RTOS_TYPES_H */
