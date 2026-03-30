#ifndef NPU_NETWORK_RUNNER_H
#define NPU_NETWORK_RUNNER_H

#include "npu_rtos_driver.h"
#include "operator_descriptor_rtos.h"

/* 执行整张算子图的一次推理请求。 */
typedef struct {
  const OperatorDescriptor *ops;
  size_t op_count;
  uint32_t job_id_base;
  uintptr_t instruction_base_cpu;
  uint64_t instruction_base_dma;
  uintptr_t input_cpu;
  uint64_t input_dma;
  size_t input_size;
  TickType_t wait_timeout;
} npu_infer_request_t;

/* 图执行器返回的最终输出元信息。 */
typedef struct {
  int status;
  uint32_t output_task_id;
  uintptr_t output_cpu;
  uint64_t output_dma;
  size_t output_size;
} npu_infer_result_t;

/* 通过 RTOS 驱动接口按依赖顺序执行所有算子。 */
int npu_run_operator_graph(const npu_infer_request_t *req,
                           npu_infer_result_t *res);

#endif /* NPU_NETWORK_RUNNER_H */
