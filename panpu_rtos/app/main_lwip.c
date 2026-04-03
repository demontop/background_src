#include "../board/panpu_diag.h"
#include "../board/panpu_platform.h"
#include "../../include/uvm_test_lib.h"

#include "panpu_lwip_demo.h"

#include "FreeRTOS.h"
#include "task.h"

int main(void) {
  panpu_diag_mark(PANPU_DIAG_TEST_START);
  panpu_diag_putc('M');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("M\n");
#endif

  panpu_platform_init();
  panpu_diag_putc('P');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("P\n");
#endif

  panpu_lwip_demo_start();
  panpu_diag_putc('S');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("S\n");
#endif
  vTaskStartScheduler();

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
