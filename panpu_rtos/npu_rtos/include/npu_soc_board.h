#ifndef NPU_SOC_BOARD_H
#define NPU_SOC_BOARD_H

#include <stddef.h>
#include <stdint.h>
#include "../../../include/panpu.h"

/*
 * Board-level SoC defaults for the local NPU runtime.
 * Override these macros with the real ASIC register map before enabling NPU.
 */

#ifndef NPU_SOC_CORE_COUNT
#define NPU_SOC_CORE_COUNT 2U
#endif

#ifndef NPU_SOC_NPU0_REG_BASE
#if defined(NPU_CFG0_BASE)
#define NPU_SOC_NPU0_REG_BASE ((uintptr_t)NPU_CFG0_BASE)
#else
#define NPU_SOC_NPU0_REG_BASE 0xE0000000UL
#endif
#endif

#ifndef NPU_SOC_NPU1_REG_BASE
#if defined(NPU_CFG1_BASE)
#define NPU_SOC_NPU1_REG_BASE ((uintptr_t)NPU_CFG1_BASE)
#else
#define NPU_SOC_NPU1_REG_BASE 0xE0001000UL
#endif
#endif

#ifndef NPU_SOC_IRQ_INVALID
#define NPU_SOC_IRQ_INVALID UINT32_MAX
#endif

/*
 * Default to polling mode until the real IRQ routing is known.
 * Only set a concrete IRQ number after the done interrupt is wired
 * into an NVIC vector and an ISR wrapper is defined below.
 */
#ifndef NPU_SOC_NPU0_IRQ
#define NPU_SOC_NPU0_IRQ NPU_SOC_IRQ_INVALID
#endif

#ifndef NPU_SOC_NPU1_IRQ
#define NPU_SOC_NPU1_IRQ NPU_SOC_IRQ_INVALID
#endif

#ifndef NPU_SOC_IRQ_PREEMPT_PRIORITY
#define NPU_SOC_IRQ_PREEMPT_PRIORITY 5U
#endif

#ifndef NPU_SOC_IRQ_SUBPRIORITY
#define NPU_SOC_IRQ_SUBPRIORITY 0U
#endif

/*
 * Define these only when the NPU done interrupt is routed into a concrete
 * vector. In the legacy STM-style startup you can use handlers such as
 * EXTI15_10_IRQHandler. In background_src/startup_ARMCM7.s you can also map
 * them to Interrupt0_Handler ... Interrupt9_Handler.
 */
#if defined(NPU_SOC_NPU0_ISR_NAME)
#define NPU_SOC_NPU0_IRQ_ROUTED 1U
#else
#define NPU_SOC_NPU0_IRQ_ROUTED 0U
#endif

#if defined(NPU_SOC_NPU1_ISR_NAME)
#define NPU_SOC_NPU1_IRQ_ROUTED 1U
#else
#define NPU_SOC_NPU1_IRQ_ROUTED 0U
#endif

/*
 * Register offsets aligned with the delivered runtime's MMIO layout.
 */
#define NPU_SOC_REG_IDMA_ENABLE 0x00U
#define NPU_SOC_REG_IDMA_CTRL 0x0CU
#define NPU_SOC_REG_IDMA_DESC_TRIG 0x20U
#define NPU_SOC_REG_IDMA_SRC_ADDR 0x24U
#define NPU_SOC_REG_IDMA_WORD_NUM 0x28U
#define NPU_SOC_REG_FSM_START 0x30U
#define NPU_SOC_REG_INTC_CLEAR 0x38U
#define NPU_SOC_REG_INTC_ENABLE 0x3CU
#define NPU_SOC_REG_STATUS 0x40U

#define NPU_SOC_STATUS_DONE_BIT (1U << 1)

#ifndef NPU_SOC_DDR_BASE
#if defined(DRAM0_BASE)
#define NPU_SOC_DDR_BASE ((uint64_t)DRAM0_BASE)
#else
#define NPU_SOC_DDR_BASE 0x48000000ULL
#endif
#endif

#ifndef NPU_SOC_DDR_POOL_SIZE
#define NPU_SOC_DDR_POOL_SIZE 0x00200000ULL
#endif

#ifndef NPU_SOC_OFFLINE_WEIGHT_BASE
#define NPU_SOC_OFFLINE_WEIGHT_BASE 0x80000000U
#endif

/*
 * Leave these at zero until a real DW-DMAC path is wired in.
 * The runtime falls back to memcpy when both are zero.
 */
#ifndef NPU_SOC_DW_DMAC_UP_BASE
#define NPU_SOC_DW_DMAC_UP_BASE 0x0ULL
#endif

#ifndef NPU_SOC_DW_DMAC_DOWN_BASE
#define NPU_SOC_DW_DMAC_DOWN_BASE 0x0ULL
#endif

typedef struct {
  uintptr_t reg_base;
  uint32_t irq_num;
  const char *name;
} npu_soc_core_cfg_t;

extern const npu_soc_core_cfg_t g_npu_soc_cores[NPU_SOC_CORE_COUNT];

#endif /* NPU_SOC_BOARD_H */
