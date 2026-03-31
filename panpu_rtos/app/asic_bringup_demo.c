#include "asic_bringup_demo.h"

#include "../board/panpu_diag.h"
#include "../board/panpu_platform.h"
#include "../board/panpu_qspi.h"
#include "../../include/uvm_test_lib.h"

#include "FreeRTOS.h"
#include "task.h"

#define PANPU_BRINGUP_TASK_PRIO  (tskIDLE_PRIORITY + 1U)
#define PANPU_BRINGUP_TASK_STACK 128U

#ifndef PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY
#define PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY 0U
#endif

#ifndef PANPU_BRINGUP_DEMO_HEARTBEAT_LIMIT
#define PANPU_BRINGUP_DEMO_HEARTBEAT_LIMIT 2U
#endif

static TaskHandle_t g_panpu_bringup_task = NULL;
static StaticTask_t g_panpu_bringup_task_tcb;
static StackType_t g_panpu_bringup_task_stack[PANPU_BRINGUP_TASK_STACK];
static StaticTask_t g_idle_task_tcb;
static StackType_t g_idle_task_stack[configMINIMAL_STACK_SIZE];

static void panpu_bringup_demo_finish(int pass) {
  if (pass != 0) {
    panpu_diag_mark(PANPU_DIAG_TEST_PASS);
  } else {
    panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
  }
  panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
  panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
  uvm_exit_test();

  for (;;) {
  }
}

void vApplicationGetIdleTaskMemory(StaticTask_t **ppxIdleTaskTCBBuffer,
                                   StackType_t **ppxIdleTaskStackBuffer,
                                   uint32_t *pulIdleTaskStackSize) {
  *ppxIdleTaskTCBBuffer = &g_idle_task_tcb;
  *ppxIdleTaskStackBuffer = g_idle_task_stack;
  *pulIdleTaskStackSize = (uint32_t)configMINIMAL_STACK_SIZE;
}

static void panpu_bringup_demo_task(void *arg) {
  uint32_t heartbeat = 0U;
  int qspi_rc;
  const panpu_qspi_diag_t *qspi_diag;

  (void)arg;

  panpu_diag_putc('T');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("task\n");
#endif

  panpu_diag_putc('Q');
#if (PANPU_QSPI_FLASH_BOOT_VALIDATE_ONLY != 0U)
  qspi_rc = panpu_qspi_flash_boot_validate();
#else
  qspi_rc = panpu_qspi_probe();
#endif
  qspi_diag = panpu_qspi_diag_get();
  if (qspi_rc != PANPU_QSPI_OK) {
    panpu_diag_putc('X');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    (void)qspi_diag;
    (void)qspi_rc;
    print_test("qspi_fail\n");
#endif
    panpu_bringup_demo_finish(0);
  }

  panpu_diag_putc('J');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  (void)qspi_diag;
  print_test("qspi_ok\n");
#endif

  while (heartbeat < PANPU_BRINGUP_DEMO_HEARTBEAT_LIMIT) {
    panpu_diag_putc((char)('0' + (heartbeat & 0x0fU)));
    heartbeat++;
  }

  panpu_diag_putc('D');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("pass\n");
#endif
  panpu_bringup_demo_finish(1);
}

void panpu_bringup_demo_start(void) {
  if (g_panpu_bringup_task != NULL) {
    return;
  }

  g_panpu_bringup_task = xTaskCreateStatic(
      panpu_bringup_demo_task, "bringup", PANPU_BRINGUP_TASK_STACK, NULL,
      PANPU_BRINGUP_TASK_PRIO, g_panpu_bringup_task_stack,
      &g_panpu_bringup_task_tcb);
  if (g_panpu_bringup_task == NULL) {
    panpu_diag_putc('X');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
    print_test("xcreate_fail\n");
#endif
    panpu_diag_mark(PANPU_DIAG_TEST_FAIL);
    panpu_diag_mark(PANPU_DIAG_TEST_FINISH);
    panpu_diag_mark(PANPU_DIAG_TEST_QUIT);
    return;
  }

  panpu_diag_putc('C');
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  print_test("create\n");
#endif
}
