#include "../board/panpu_diag.h"
#include "../board/panpu_platform.h"
#include "../../include/uvm_test_lib.h"

#include "panpu_lwip_demo.h"

#if defined(PANPU_LWIP_EQOS_CLOCK_INIT) && (PANPU_LWIP_EQOS_CLOCK_INIT != 0U)
#include "../../include/sys.h"
#endif

#include "FreeRTOS.h"
#include "task.h"

#ifndef PANPU_LWIP_VERBOSE_STAGE_CODES
#define PANPU_LWIP_VERBOSE_STAGE_CODES 0U
#endif

static void panpu_main_lwip_stage(const char *tag) {
#if (PANPU_LWIP_VERBOSE_STAGE_CODES != 0U)
  const char *p = tag;

  while (*p != '\0') {
    panpu_diag_putc(*p);
    p++;
  }
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf_test("%s\n", tag);
#endif
#else
  (void)tag;
#endif
}

int main(void) {
  panpu_diag_mark(PANPU_DIAG_TEST_START);
  panpu_diag_putc('M');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("M\n");
#endif

  panpu_main_lwip_stage("M0");
#if defined(PANPU_LWIP_EQOS_CLOCK_INIT) && (PANPU_LWIP_EQOS_CLOCK_INIT != 0U)
  panpu_main_lwip_stage("M1");
  Stm32_Clock_Init(9);
  panpu_main_lwip_stage("M2");
#endif
  panpu_main_lwip_stage("M3");
  panpu_platform_init();
  panpu_main_lwip_stage("M4");
  panpu_diag_putc('P');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("P\n");
#endif

  panpu_main_lwip_stage("M5");
  panpu_lwip_demo_start();
  panpu_main_lwip_stage("M6");
  panpu_diag_putc('S');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("S\n");
#endif
  panpu_main_lwip_stage("S0");
  vTaskStartScheduler();

  panpu_main_lwip_stage("XE");
  panpu_diag_putc('E');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("E\n");
#endif
  panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);

  while (1) {
  }
}
