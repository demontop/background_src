#ifndef NPU_RTOS_RUNTIME_SERVICE_H
#define NPU_RTOS_RUNTIME_SERVICE_H

#include "common.h"
#include "npu_model_bundle.h"
#include "npu_network_runner.h"

/*
 * 统一的 RTOS NPU 运行时：
 * - 负责驱动初始化
 * - 负责把当前模型镜像装载到共享 DDR
 * - 为 demo、Net1、device_app 提供统一执行入口
 */
int npu_runtime_service_init(const npu_model_bundle_t *model);
int npu_runtime_service_init_default(void);
void npu_runtime_service_deinit(void);

bool npu_runtime_service_is_ready(void);
const npu_model_bundle_t *npu_runtime_service_get_model(void);

int npu_runtime_service_run(uint32_t job_id_base, uintptr_t input_cpu,
                            uint64_t input_dma, size_t input_size,
                            npu_infer_result_t *result);
int npu_runtime_service_release_output(uint64_t dma_addr);

#endif /* NPU_RTOS_RUNTIME_SERVICE_H */
