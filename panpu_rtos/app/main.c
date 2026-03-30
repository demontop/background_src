#include "../board/panpu_platform.h"
#include "../board/panpu_diag.h"

#include "asic_bringup_demo.h"

#include "FreeRTOS.h"
#include "task.h"

int main(void) {
  panpu_diag_mark(PANPU_DIAG_TEST_START);
  panpu_diag_putc('M');

  panpu_platform_init();
  panpu_diag_putc('P');
  
  panpu_bringup_demo_start();
  panpu_diag_putc('S');
  vTaskStartScheduler();

  panpu_diag_putc('E');
  panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);

  while (1) {
  }
}
