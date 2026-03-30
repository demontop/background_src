#ifndef NPU_RTOS_MEM_H
#define NPU_RTOS_MEM_H

#include "npu_rtos_types.h"

/* 内存池分配器上限，保证 RTOS 内存行为可预测。 */
#define NPU_RTOS_MEM_MAX_BLOCKS 128U
#define NPU_RTOS_MEM_ALIGN_BYTES 64U

/* 板级/应用层提供的静态内存池配置。 */
typedef struct {
  void *pool_cpu_base;
  uint64_t pool_dma_base;
  size_t pool_size;
} npu_mem_config_t;

/* 内存池生命周期与分配释放接口。 */
int npu_mem_init(const npu_mem_config_t *cfg);
void npu_mem_deinit(void);
int npu_mem_alloc(size_t size, npu_buffer_t *out);
int npu_mem_free(uint64_t dma_addr);

#endif /* NPU_RTOS_MEM_H */
