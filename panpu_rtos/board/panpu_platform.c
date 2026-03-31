#include "panpu_platform.h"

#include "../npu_rtos/include/npu_rtos_hal.h"
#include "../npu_rtos/include/npu_soc_board.h"

#include "FreeRTOS.h"
#include "task.h"

#include <string.h>

#define PANPU_DCACHE_LINE_SIZE 32U
#define NPU_SOC_NPU0_PLACEHOLDER_BASE 0xE0000000UL
#define NPU_SOC_NPU1_PLACEHOLDER_BASE 0xE0001000UL
#define NPU_SOC_PLACEHOLDER_DDR_BASE  0x48000000ULL

uint32_t SystemCoreClock = PANPU_SYSCLK_HZ;
uint32_t SystemD2Clock = PANPU_D2CLK_HZ;
const uint8_t D1CorePrescTable[16] = {0U, 0U, 0U, 0U, 1U, 2U, 3U, 4U,
                                      1U, 2U, 3U, 4U, 6U, 7U, 8U, 9U};

static volatile uint32_t g_panpu_boot_tick_ms = 0U;
static bool g_panpu_platform_ready = false;
static bool g_panpu_dwt_ready = false;
static uint32_t g_panpu_dwt_last_cycles = 0U;
static uint64_t g_panpu_dwt_wrap_cycles = 0ULL;

void panpu_qspi_board_init(void) __attribute__((weak));

#ifndef PANPU_QSPI_SKIP_BOARD_INIT
#define PANPU_QSPI_SKIP_BOARD_INIT 0U
#endif

static void panpu_platform_lowlevel_init(void) {
#if defined(__FPU_USED) && (__FPU_PRESENT == 1U) && (__FPU_USED == 1U)
  SCB->CPACR |= ((3UL << 20U) | (3UL << 22U));
#endif

  set_vector_table();

#if (PANPU_ENABLE_ITM_TRACE != 0U)
  enable_itm();
#endif

#if (__ICACHE_PRESENT == 1U) && (PANPU_ENABLE_ICACHE != 0U)
  SCB_EnableICache();
#endif

#if (__DCACHE_PRESENT == 1U) && (PANPU_ENABLE_DCACHE != 0U)
  SCB_EnableDCache();
#endif
}

static uintptr_t align_down(uintptr_t addr, uintptr_t align) {
  return addr & ~(align - 1U);
}

static uintptr_t align_up(uintptr_t addr, uintptr_t align) {
  return (addr + align - 1U) & ~(align - 1U);
}

static void panpu_dwt_time_init(void) {
#if (PANPU_ENABLE_DWT_TIMER == 0U)
  return;
#else
  if (g_panpu_dwt_ready) {
    return;
  }

  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0U;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  g_panpu_dwt_last_cycles = 0U;
  g_panpu_dwt_wrap_cycles = 0ULL;
  g_panpu_dwt_ready = true;
#endif
}

static bool npu_board_has_placeholder_config(uint32_t core_count) {
  if ((NPU_SOC_NPU0_REG_BASE == NPU_SOC_NPU0_PLACEHOLDER_BASE) ||
      (NPU_SOC_DDR_BASE == NPU_SOC_PLACEHOLDER_DDR_BASE)) {
    return true;
  }

#if NPU_SOC_CORE_COUNT > 1U
  if ((core_count > 1U) &&
      (NPU_SOC_NPU1_REG_BASE == NPU_SOC_NPU1_PLACEHOLDER_BASE)) {
    return true;
  }
#endif

  return false;
}

static bool npu_board_irq_is_configured(uint32_t core_id) {
  if (g_npu_soc_cores[core_id].irq_num == NPU_SOC_IRQ_INVALID) {
    return false;
  }

  switch (core_id) {
  case 0U:
    return (NPU_SOC_NPU0_IRQ_ROUTED != 0U);
#if NPU_SOC_CORE_COUNT > 1U
  case 1U:
    return (NPU_SOC_NPU1_IRQ_ROUTED != 0U);
#endif
  default:
    return false;
  }
}

static uint64_t panpu_read_time_us_locked(void) {
#if (PANPU_ENABLE_DWT_TIMER == 0U)
  return ((uint64_t)g_panpu_boot_tick_ms) * 1000ULL;
#else
  uint64_t total_cycles;
  uint32_t now_cycles;

  panpu_dwt_time_init();
  now_cycles = DWT->CYCCNT;
  if (now_cycles < g_panpu_dwt_last_cycles) {
    g_panpu_dwt_wrap_cycles += (1ULL << 32);
  }
  g_panpu_dwt_last_cycles = now_cycles;
  total_cycles = g_panpu_dwt_wrap_cycles + (uint64_t)now_cycles;

  if (SystemCoreClock == 0U) {
    return ((uint64_t)g_panpu_boot_tick_ms) * 1000ULL;
  }

  return (total_cycles * 1000000ULL) / (uint64_t)SystemCoreClock;
#endif
}

void SystemInit(void) {
  panpu_platform_lowlevel_init();
  SystemCoreClockUpdate();
}

void SystemCoreClockUpdate(void) {
  SystemCoreClock = PANPU_SYSCLK_HZ;
  SystemD2Clock = PANPU_D2CLK_HZ;
}

__attribute__((weak)) void panpu_platform_board_init(void) {
#if (PANPU_QSPI_SKIP_BOARD_INIT != 0U)
  return;
#else
  if (panpu_qspi_board_init != 0) {
    panpu_qspi_board_init();
  }
#endif
}

void panpu_platform_init(void) {
  if (g_panpu_platform_ready) {
    return;
  }

  SystemCoreClockUpdate();
  panpu_platform_lowlevel_init();
  panpu_platform_board_init();
  panpu_dwt_time_init();
  g_panpu_platform_ready = true;
}

void panpu_platform_runtime_stats_init(void) { panpu_dwt_time_init(); }

uint32_t panpu_platform_runtime_stats_counter(void) {
  return (uint32_t)panpu_platform_time_us();
}

uint64_t panpu_platform_time_us(void) {
  uint32_t primask;
  uint64_t time_us;

  primask = __get_PRIMASK();
  __disable_irq();
  time_us = panpu_read_time_us_locked();
  if (primask == 0U) {
    __enable_irq();
  }

  return time_us;
}

void panpu_platform_delay_us(uint32_t us) {
  uint64_t deadline = panpu_platform_time_us() + (uint64_t)us;
  while (panpu_platform_time_us() < deadline) {
  }
}

void panpu_platform_delay_ms(uint32_t ms) {
  while (ms-- != 0U) {
    panpu_platform_delay_us(1000U);
  }
}

void panpu_platform_systick_tick(void) { g_panpu_boot_tick_ms++; }

uint32_t panpu_platform_boot_tick_ms(void) { return g_panpu_boot_tick_ms; }

int panpu_platform_scheduler_started(void) {
#if defined(INCLUDE_xTaskGetSchedulerState) && (INCLUDE_xTaskGetSchedulerState == 1)
  return (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED);
#else
  return 0;
#endif
}

int npu_board_irq_init(uint32_t core_count) {
  uint32_t i;
  uint32_t valid_count = core_count;

  if (valid_count > NPU_SOC_CORE_COUNT) {
    valid_count = NPU_SOC_CORE_COUNT;
  }

  if (npu_board_has_placeholder_config(valid_count)) {
    return -1;
  }

  panpu_dwt_time_init();

  for (i = 0U; i < valid_count; i++) {
    IRQn_Type irqn;
    uint32_t priority;

    if (!npu_board_irq_is_configured(i)) {
      continue;
    }

    irqn = (IRQn_Type)g_npu_soc_cores[i].irq_num;
    priority = NVIC_EncodePriority(NVIC_GetPriorityGrouping(),
                                   NPU_SOC_IRQ_PREEMPT_PRIORITY,
                                   NPU_SOC_IRQ_SUBPRIORITY);
    NVIC_SetPriority(irqn, priority);
    NVIC_EnableIRQ(irqn);
  }

  return 0;
}

void npu_board_irq_deinit(uint32_t core_count) {
  uint32_t i;
  uint32_t valid_count = core_count;

  if (valid_count > NPU_SOC_CORE_COUNT) {
    valid_count = NPU_SOC_CORE_COUNT;
  }

  for (i = 0U; i < valid_count; i++) {
    if (!npu_board_irq_is_configured(i)) {
      continue;
    }

    NVIC_DisableIRQ((IRQn_Type)g_npu_soc_cores[i].irq_num);
  }
}

void npu_board_writel(uintptr_t addr, uint32_t value) {
  __DSB();
  *(volatile uint32_t *)addr = value;
  __DSB();
}

uint32_t npu_board_readl(uintptr_t addr) {
  uint32_t value;

  __DSB();
  value = *(volatile uint32_t *)addr;
  __DSB();
  return value;
}

void npu_board_dcache_flush(uintptr_t addr, size_t size) {
#if (__DCACHE_PRESENT == 1U) && (PANPU_ENABLE_DCACHE != 0U)
  uintptr_t start;
  uintptr_t end;
  int32_t len;

  if (size == 0U) {
    return;
  }

  start = align_down(addr, PANPU_DCACHE_LINE_SIZE);
  end = align_up(addr + size, PANPU_DCACHE_LINE_SIZE);
  len = (int32_t)(end - start);
#if defined(SCB_CleanDCache_by_Addr)
  SCB_CleanDCache_by_Addr((uint32_t *)start, len);
#else
  (void)start;
  (void)len;
  SCB_CleanDCache();
#endif
  __DSB();
  __ISB();
#else
  (void)addr;
  (void)size;
#endif
}

void npu_board_dcache_invalidate(uintptr_t addr, size_t size) {
#if (__DCACHE_PRESENT == 1U) && (PANPU_ENABLE_DCACHE != 0U)
  uintptr_t start;
  uintptr_t end;
  int32_t len;

  if (size == 0U) {
    return;
  }

  start = align_down(addr, PANPU_DCACHE_LINE_SIZE);
  end = align_up(addr + size, PANPU_DCACHE_LINE_SIZE);
  len = (int32_t)(end - start);
#if defined(SCB_InvalidateDCache_by_Addr)
  SCB_InvalidateDCache_by_Addr((uint32_t *)start, len);
#else
  (void)start;
  (void)len;
  SCB_InvalidateDCache();
#endif
  __DSB();
  __ISB();
#else
  (void)addr;
  (void)size;
#endif
}

int npu_board_dma_memcpy(uint64_t src_addr, uint64_t dst_addr, size_t bytes,
                         npu_dma_dir_t dir) {
  (void)dir;

  if ((src_addr == 0ULL) || (dst_addr == 0ULL) || (bytes == 0U)) {
    return -1;
  }

  memcpy((void *)(uintptr_t)dst_addr, (const void *)(uintptr_t)src_addr, bytes);
  return 0;
}

uint64_t npu_board_time_us(void) { return panpu_platform_time_us(); }
