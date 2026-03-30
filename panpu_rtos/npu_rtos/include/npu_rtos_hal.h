#ifndef NPU_RTOS_HAL_H
#define NPU_RTOS_HAL_H

#include "npu_rtos_types.h"

/* DMA 方向抽象，与历史 RC/EP 命名保持一致。 */
typedef enum {
  NPU_DMA_RC_TO_EP = 0,
  NPU_DMA_EP_TO_RC = 1
} npu_dma_dir_t;

/* HAL 生命周期接口。 */
int npu_hal_init(uint32_t core_count);
void npu_hal_deinit(void);

/* NPU 核执行控制接口。 */
int npu_hal_start(uint32_t core_id, const npu_operator_task_t *task);
int npu_hal_poll_done(uint32_t core_id, bool *done);
int npu_hal_fetch_result(uint32_t core_id, npu_task_result_t *result);
int npu_hal_reset_core(uint32_t core_id);

/* 可选 DMA 加速钩子，仿真后端可回退到内存拷贝。 */
int npu_hal_dma_copy(uint64_t src_addr, uint64_t dst_addr, size_t bytes,
                     npu_dma_dir_t dir);

/* 板级缓存/MMIO 钩子，供上层在装载模型或填充输入时复用。 */
int npu_board_irq_init(uint32_t core_count);
void npu_board_irq_deinit(uint32_t core_count);
void npu_board_writel(uintptr_t addr, uint32_t value);
uint32_t npu_board_readl(uintptr_t addr);
void npu_board_dcache_flush(uintptr_t addr, size_t size);
void npu_board_dcache_invalidate(uintptr_t addr, size_t size);
int npu_board_dma_memcpy(uint64_t src_addr, uint64_t dst_addr, size_t bytes,
                         npu_dma_dir_t dir);
uint64_t npu_board_time_us(void);

/* 用于时延统计的单调时间源。 */
uint64_t npu_hal_get_time_us(void);

#endif /* NPU_RTOS_HAL_H */
