#ifndef PANPU_PLATFORM_H
#define PANPU_PLATFORM_H

#include "../../include/system_panpu.h"
#include "../../include/sys.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef PANPU_SYSCLK_HZ
#define PANPU_SYSCLK_HZ 200000000U
#endif

#ifndef PANPU_D2CLK_HZ
#define PANPU_D2CLK_HZ PANPU_SYSCLK_HZ
#endif

#ifndef PANPU_ENABLE_ICACHE
#define PANPU_ENABLE_ICACHE 1U
#endif

#ifndef PANPU_ENABLE_DCACHE
#define PANPU_ENABLE_DCACHE 1U
#endif

#ifndef PANPU_ENABLE_ITM_TRACE
#define PANPU_ENABLE_ITM_TRACE 0U
#endif

#ifndef PANPU_ENABLE_DWT_TIMER
#define PANPU_ENABLE_DWT_TIMER 0U
#endif

/*
 * Override this if the ETH IRQ vector name differs on the final ASIC.
 * Examples:
 *   #define PANPU_ETH_ISR_NAME ETH_IRQHandler
 *   #define PANPU_ETH_ISR_NAME Interrupt0_Handler
 */
#ifndef PANPU_ETH_ISR_NAME
#define PANPU_ETH_ISR_NAME ETH_IRQHandler
#endif

void SystemInit(void);
void SystemCoreClockUpdate(void);

void panpu_platform_init(void);
void panpu_platform_board_init(void);

void panpu_platform_runtime_stats_init(void);
uint32_t panpu_platform_runtime_stats_counter(void);

uint64_t panpu_platform_time_us(void);
void panpu_platform_delay_us(uint32_t us);
void panpu_platform_delay_ms(uint32_t ms);

void panpu_platform_systick_tick(void);
uint32_t panpu_platform_boot_tick_ms(void);
int panpu_platform_scheduler_started(void);

#endif /* PANPU_PLATFORM_H */
