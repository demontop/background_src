/*
 * CDNS QSPI bare-metal example
 *
 * Reuse the shared panpu_qspi bring-up path so the standalone qspi ctest and
 * the RTOS bring-up exercise the same controller initialization and probe flow.
 */

#include "../../include/uvm_test_lib.h"
#include "../../include/panpu.h"
#include "../../panpu_rtos/board/panpu_qspi.h"

#ifndef PANPU_QSPI_SIM_CONTROLLER_BASE
#define PANPU_QSPI_SIM_CONTROLLER_BASE 0x400c0000UL
#endif

#ifndef CDNS_QSPI_EXAMPLE_BASE_ADDR
#define CDNS_QSPI_EXAMPLE_BASE_ADDR PANPU_QSPI_SIM_CONTROLLER_BASE
#endif

#define PANPU_QSPI_CONTROLLER_BASE CDNS_QSPI_EXAMPLE_BASE_ADDR
#define PANPU_QSPI_ENABLE_CLOCK_INIT 0U
#define PANPU_QSPI_CAPTURE_MODULE_ID 0U

void SystemInit(void) {}

static void CDNS_QSPI_ExampleFaultCapture(uint32_t code) {
  const panpu_qspi_diag_t *diag = panpu_qspi_diag_get();
  const uint32_t trace = panpu_qspi_trace_get();
  const uint32_t icsr = SCB->ICSR;
  const uint32_t cfsr = SCB->CFSR;
  const uint32_t hfsr = SCB->HFSR;
  const uint32_t bfar = SCB->BFAR;
  const uint32_t mmfar = SCB->MMFAR;

  __disable_irq();
  printf_test("f=%x t=%x s=%x i=%x p=%x c=%x st=%x\n", code, trace,
              diag->step, diag->init_rc, diag->probe_rc, diag->config,
              diag->flash_status);
  printf_test("i=%x c=%x h=%x b=%x m=%x\n", icsr, cfsr, hfsr, bfar, mmfar);
  sim_fail();
  sim_finish();
  while (1) {
  }
}

void HardFault_Handler(void) { CDNS_QSPI_ExampleFaultCapture(0xE1U); }

void MemManage_Handler(void) { CDNS_QSPI_ExampleFaultCapture(0xE2U); }

void BusFault_Handler(void) { CDNS_QSPI_ExampleFaultCapture(0xE3U); }

void UsageFault_Handler(void) { CDNS_QSPI_ExampleFaultCapture(0xE4U); }

void ADC1_IRQHandler(void) { CDNS_QSPI_ExampleFaultCapture(0xA1U); }

int CDNS_QSPI_ExampleRun(void) { return panpu_qspi_probe(); }

int main(void) {
  u16 err_cnt;

  Stm32_Clock_Init(9);
  __disable_irq();

  printf_test("b=%x\n", (u32)CDNS_QSPI_EXAMPLE_BASE_ADDR);

  err_cnt = (u16)CDNS_QSPI_ExampleRun();

  if (err_cnt != 0U) {
    const panpu_qspi_diag_t *diag = panpu_qspi_diag_get();

    printf_test("e=%x t=%x s=%x i=%x p=%x\n", err_cnt, panpu_qspi_trace_get(),
                diag->step, diag->init_rc, diag->probe_rc);
    uvm_error_index(err_cnt);
  }

  uvm_exit_test();
  while (1) {
  }
}

#include "../../include/cdns_qspi.c"
#include "../../panpu_rtos/board/panpu_qspi.c"
