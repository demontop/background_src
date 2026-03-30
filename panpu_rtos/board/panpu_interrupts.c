#include "panpu_platform.h"
#include "panpu_diag.h"
#include "../../include/uvm_test_lib.h"

#include "../app/npu_rtos_integration.h"
#include "../npu_rtos/include/npu_soc_board.h"

#include "panpu_eth_driver.h"

#include "FreeRTOS.h"

extern void xPortSysTickHandler(void);
extern void panpu_systick_hal_handler(void);

static void panpu_fault_halt(char code) {
  panpu_diag_putc('F');
  panpu_diag_putc(code);
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("fault\n");
#endif
  panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
  __disable_irq();
  while (1) {
  }
}

void NMI_Handler(void) { panpu_fault_halt('N'); }

void HardFault_Handler(void) { panpu_fault_halt('H'); }

void MemManage_Handler(void) { panpu_fault_halt('M'); }

void BusFault_Handler(void) { panpu_fault_halt('B'); }

void UsageFault_Handler(void) { panpu_fault_halt('U'); }

void DebugMon_Handler(void) {}

void SysTick_Handler(void) {
  panpu_systick_hal_handler();
  panpu_platform_systick_tick();
  if (panpu_platform_scheduler_started()) {
    xPortSysTickHandler();
  }
}

#if PANPU_ENABLE_LWIP_STACK
void PANPU_ETH_ISR_NAME(void) { panpu_eth_driver_irq_handler(); }
#endif

#if defined(NPU_SOC_NPU0_ISR_NAME)
void NPU_SOC_NPU0_ISR_NAME(void) { npu_rtos_irq_core_done_from_isr(0U); }
#endif

#if defined(NPU_SOC_NPU1_ISR_NAME)
void NPU_SOC_NPU1_ISR_NAME(void) { npu_rtos_irq_core_done_from_isr(1U); }
#endif
