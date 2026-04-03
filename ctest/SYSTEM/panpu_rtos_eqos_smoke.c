/*
 * ltrun entry for the standalone EQOS smoke flow.
 * main() lives in panpu_rtos/app/main_eqos_smoke.c.
 */

#define PANPU_ENABLE_LOG_PRINT 1U
#define PANPU_DIAG_ENABLE_STAGE_CODES 1U
#define PANPU_ETH_EXTERNAL_BOARD_IMPL 1U

#ifndef PANPU_ETH_EQOS_BASE
#define PANPU_ETH_EQOS_BASE 0x40050000UL
#endif

#ifndef PANPU_ETH_DESC_LOW_BASE
#define PANPU_ETH_DESC_LOW_BASE 0x80000000UL
#endif

#ifndef PANPU_ETH_DESC_DMA_HIGH
#define PANPU_ETH_DESC_DMA_HIGH 0x00000001UL
#endif

#include "../../panpu_rtos/board/panpu_eth_driver.c"
#include "../../panpu_rtos/board/panpu_eth_eqos.c"

#include "../../panpu_rtos/app/main_eqos_smoke.c"
