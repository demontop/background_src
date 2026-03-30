#include "npu_soc_board.h"

/*
 * 默认 SoC 双 NPU 核配置（对应架构图里的 npu_system_0 / npu_system_1）。
 * 如果你的芯片地址/中断不同，直接改 npu_soc_board.h 宏即可。
 */
/* 导出给 MMIO HAL 使用的每核寄存器/中断映射表。 */
const npu_soc_core_cfg_t g_npu_soc_cores[NPU_SOC_CORE_COUNT] = {
    {
        .reg_base = (uintptr_t)NPU_SOC_NPU0_REG_BASE,
        .irq_num = NPU_SOC_NPU0_IRQ,
        .name = "npu_system_0",
    },
#if NPU_SOC_CORE_COUNT > 1
    {
        .reg_base = (uintptr_t)NPU_SOC_NPU1_REG_BASE,
        .irq_num = NPU_SOC_NPU1_IRQ,
        .name = "npu_system_1",
    },
#endif
};
