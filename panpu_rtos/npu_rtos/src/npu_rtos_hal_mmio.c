#include "npu_rtos_hal.h"

#include "npu_soc_board.h"

#include <string.h>

/* 单硬件核的 MMIO 运行状态。 */
typedef struct {
  bool busy;
  uint32_t task_id;
  uintptr_t reg_base;
} npu_mmio_core_t;

/* 所有启用 NPU 核的 MMIO HAL 全局上下文。 */
typedef struct {
  uint32_t core_count;
  npu_mmio_core_t cores[NPU_RTOS_MAX_CORES];
} npu_mmio_ctx_t;

static npu_mmio_ctx_t g_mmio;

/* 板级弱符号钩子，可在 BSP 中重载缓存/MMIO 策略。 */
__attribute__((weak)) int npu_board_irq_init(uint32_t core_count) {
  (void)core_count;
  return 0;
}

__attribute__((weak)) void npu_board_irq_deinit(uint32_t core_count) {
  (void)core_count;
}

__attribute__((weak)) void npu_board_writel(uintptr_t addr, uint32_t value) {
  *(volatile uint32_t *)addr = value;
}
//
__attribute__((weak)) uint32_t npu_board_readl(uintptr_t addr) {
  return *(volatile uint32_t *)addr;
}

__attribute__((weak)) void npu_board_dcache_flush(uintptr_t addr, size_t size) {
  (void)addr;
  (void)size;
}

__attribute__((weak)) void npu_board_dcache_invalidate(uintptr_t addr,
                                                       size_t size) {
  (void)addr;
  (void)size;
}

__attribute__((weak)) int npu_board_dma_memcpy(uint64_t src_addr,
                                               uint64_t dst_addr, size_t bytes,
                                               npu_dma_dir_t dir) {
  (void)dir;
  memcpy((void *)(uintptr_t)dst_addr, (const void *)(uintptr_t)src_addr, bytes);
  return 0;
}

__attribute__((weak)) uint64_t npu_board_time_us(void) {
  TickType_t ticks = xTaskGetTickCount();
  return pdMS_TO_US((uint64_t)ticks * (uint64_t)portTICK_PERIOD_MS);
}

/* 拼接指定核与偏移对应的 MMIO 寄存器地址。 */
static inline uintptr_t reg_addr(uint32_t core_id, uint32_t offset) {
  return g_mmio.cores[core_id].reg_base + (uintptr_t)offset;
}

/*
 * 注意：
 * 这里假设 instruction_dma 对应地址在 ARM 可直接访问（1:1 映射或 ioremap）。
 * 如果你平台不可直接访问 DMA 物理地址，请在板级层先做地址转换。
 */
/* 对指令缓冲进行运行时输入/输出/权重 DMA 地址补丁。 */
static void patch_runtime_instructions(const npu_operator_task_t *task) {
  uint32_t i;
  uint32_t j;
  uintptr_t base = task->instruction_cpu;
  const uint32_t words_per_group = 27U;
  uint32_t group = (task->group == 0U) ? 1U : (uint32_t)task->group;

  if (base == (uintptr_t)0U) {
    base = (uintptr_t)task->instruction_dma;
  }

  npu_board_dcache_invalidate(base, group * words_per_group * sizeof(uint32_t));

  for (i = 0U; i < group; i++) {
    uintptr_t group_base = base + (uintptr_t)i * words_per_group * 4U;
    uint32_t origin_fmap = npu_board_readl(group_base);
    uint32_t origin_out = npu_board_readl(group_base + 12U * 4U);

    for (j = 0U; j < 12U; j++) {
      uintptr_t fmap_reg = group_base + (uintptr_t)j * 4U;
      uintptr_t out_reg = group_base + (uintptr_t)(12U + j) * 4U;
      uint32_t fmap_offset = npu_board_readl(fmap_reg) - origin_fmap;
      uint32_t out_offset = npu_board_readl(out_reg) - origin_out;

      npu_board_writel(fmap_reg, (uint32_t)(task->input_dma + fmap_offset));
      npu_board_writel(out_reg, (uint32_t)(task->output_dma + out_offset));
    }

    {
      uintptr_t weight_reg = group_base + 24U * 4U;
      uint32_t weight_addr = npu_board_readl(weight_reg);
      /*
       * 仅对仍处于离线地址域的值做一次平移。
       * 这样模型镜像被重复提交时，不会把已修正过的权重地址再次累加。
       */
      if (weight_addr >= NPU_SOC_OFFLINE_WEIGHT_BASE) {
        npu_board_writel(
            weight_reg,
            (uint32_t)(weight_addr - NPU_SOC_OFFLINE_WEIGHT_BASE +
                       (uint32_t)task->image_dma_base));
      }
    }
  }

  npu_board_dcache_flush(base, group * words_per_group * sizeof(uint32_t));
}

/* 初始化 MMIO HAL，校验核数并建立寄存器基址映射。 */
int npu_hal_init(uint32_t core_count) {
  uint32_t i;
  uint32_t valid_count;

  memset(&g_mmio, 0, sizeof(g_mmio));
  if (core_count == 0U) {
    return -1;
  }

  valid_count = core_count;
  if (valid_count > NPU_SOC_CORE_COUNT) {
    valid_count = NPU_SOC_CORE_COUNT;
  }
  if (valid_count > NPU_RTOS_MAX_CORES) {
    valid_count = NPU_RTOS_MAX_CORES;
  }

  for (i = 0U; i < valid_count; i++) {
    g_mmio.cores[i].reg_base = g_npu_soc_cores[i].reg_base;
    g_mmio.cores[i].busy = false;
    g_mmio.cores[i].task_id = 0U;
  }
  g_mmio.core_count = valid_count;
  return 0;
}

/* 重置 MMIO HAL 上下文。 */
void npu_hal_deinit(void) { memset(&g_mmio, 0, sizeof(g_mmio)); }

/* 配置寄存器并在指定核启动一个算子任务。 */
int npu_hal_start(uint32_t core_id, const npu_operator_task_t *task) {
  uint32_t words;
  uintptr_t base;

  if ((task == NULL) || (core_id >= g_mmio.core_count)) {
    return -1;
  }
  if (g_mmio.cores[core_id].busy) {
    return -1;
  }
  if (((task->instruction_cpu == (uintptr_t)0U) &&
       (task->instruction_dma == 0ULL)) ||
      (task->instruction_size == 0U)) {
    return -1;
  }

  base = g_mmio.cores[core_id].reg_base;
  g_mmio.cores[core_id].busy = true;
  g_mmio.cores[core_id].task_id = task->task_id;

  patch_runtime_instructions(task);

  npu_board_writel(base + NPU_SOC_REG_IDMA_CTRL, 0x22U);
  npu_board_writel(base + NPU_SOC_REG_IDMA_SRC_ADDR,
                   (uint32_t)(task->instruction_dma & 0xFFFFFFFFULL));

  words = (uint32_t)(task->instruction_size / 4U) + 16U;
  npu_board_writel(base + NPU_SOC_REG_IDMA_WORD_NUM, words);
  npu_board_writel(base + NPU_SOC_REG_IDMA_DESC_TRIG, 1U);
  npu_board_writel(base + NPU_SOC_REG_INTC_ENABLE, 0x01U);
  npu_board_writel(base + NPU_SOC_REG_IDMA_ENABLE, 0x01U);
  npu_board_writel(base + NPU_SOC_REG_FSM_START, 0U);
  return 0;
}

/* 轮询运行中核的硬件完成位。 */
int npu_hal_poll_done(uint32_t core_id, bool *done) {
  uint32_t status;
  if ((done == NULL) || (core_id >= g_mmio.core_count)) {
    return -1;
  }
  if (!g_mmio.cores[core_id].busy) {
    *done = false;
    return 0;
  }
  status = npu_board_readl(reg_addr(core_id, NPU_SOC_REG_STATUS));
  *done = ((status & NPU_SOC_STATUS_DONE_BIT) != 0U);
  return 0;
}

/* 读取完成状态、清中断并将核标记为空闲。 */
int npu_hal_fetch_result(uint32_t core_id, npu_task_result_t *result) {
  uint32_t status;
  if ((result == NULL) || (core_id >= g_mmio.core_count)) {
    return -1;
  }
  if (!g_mmio.cores[core_id].busy) {
    return -1;
  }

  status = npu_board_readl(reg_addr(core_id, NPU_SOC_REG_STATUS));
  if ((status & NPU_SOC_STATUS_DONE_BIT) == 0U) {
    return -1;
  }

  npu_board_writel(reg_addr(core_id, NPU_SOC_REG_INTC_CLEAR), 0x07U);
  if (result->output_size > 0U) {
    uintptr_t output_addr = result->output_cpu;
    if (output_addr == (uintptr_t)0U) {
      output_addr = (uintptr_t)result->output_dma;
    }
    if (output_addr != (uintptr_t)0U) {
      npu_board_dcache_invalidate(output_addr, result->output_size);
    }
  }

  result->status = NPU_TASK_STATUS_DONE;
  g_mmio.cores[core_id].busy = false;
  g_mmio.cores[core_id].task_id = 0U;
  return 0;
}

/* 超时/异常后强制将核复位为空闲。 */
int npu_hal_reset_core(uint32_t core_id) {
  uintptr_t base;
  if (core_id >= g_mmio.core_count) {
    return -1;
  }
  base = g_mmio.cores[core_id].reg_base;
  npu_board_writel(base + NPU_SOC_REG_INTC_ENABLE, 0U);
  npu_board_writel(base + NPU_SOC_REG_INTC_CLEAR, 0x07U);
  g_mmio.cores[core_id].busy = false;
  g_mmio.cores[core_id].task_id = 0U;
  return 0;
}

/* DMA 复制封装，转交板级实现。 */
int npu_hal_dma_copy(uint64_t src_addr, uint64_t dst_addr, size_t bytes,
                     npu_dma_dir_t dir) {
  if ((src_addr == 0ULL) || (dst_addr == 0ULL) || (bytes == 0U)) {
    return -1;
  }
  return npu_board_dma_memcpy(src_addr, dst_addr, bytes, dir);
}

/* 返回用于时延统计的单调时间戳。 */
uint64_t npu_hal_get_time_us(void) { return npu_board_time_us(); }
