/*
 * ltrun entry for the minimal PaNPU RTOS bring-up flow.
 * main() lives in panpu_rtos/app/main.c.
 */

#ifdef VECT_TAB_FLASH
#define PANPU_ENABLE_ITM_TRACE 1U
#else
#define PANPU_ENABLE_ITM_TRACE 0U
#endif
#define PANPU_ENABLE_ICACHE 0U
#define PANPU_ENABLE_DCACHE 0U
#define PANPU_ENABLE_DWT_TIMER 0U
#define PANPU_ENABLE_LOG_PRINT 0U
#define PANPU_DIAG_ENABLE_STAGE_CODES 1U
#define PANPU_DIAG_ENABLE_AXI_MIRROR 0U
#define PANPU_DIAG_AXI_MIRROR_BASE 0x40160000U
#define PANPU_QSPI_SIM_CONTROLLER_BASE 0x400c0000UL
#define PANPU_QSPI_CONTROLLER_BASE PANPU_QSPI_SIM_CONTROLLER_BASE
#define PANPU_QSPI_ENABLE_CLOCK_INIT 0U
#define PANPU_QSPI_CAPTURE_MODULE_ID 0U

#ifdef VECT_TAB_FLASH
#define PANPU_QSPI_SKIP_BOARD_INIT 1U
#define PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY 1U
#else
#define PANPU_QSPI_SKIP_BOARD_INIT 0U
#define PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY 0U
#endif

#include "../../panpu_rtos/third_party/FreeRTOS/list.c"
#include "../../panpu_rtos/third_party/FreeRTOS/tasks.c"
#include "../../panpu_rtos/third_party/FreeRTOS/portable/GCC/ARM_CM7/r0p1/port.c"

#include "../../panpu_rtos/board/panpu_platform.c"
#include "../../include/cdns_qspi.c"
#include "../../panpu_rtos/board/panpu_qspi.c"
#include "../../panpu_rtos/board/panpu_interrupts.c"

#include "../../panpu_rtos/app/main.c"
#include "../../panpu_rtos/app/asic_bringup_demo.c"
