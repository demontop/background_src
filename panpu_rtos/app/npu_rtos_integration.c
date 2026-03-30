#include "npu_rtos_integration.h"

#include "FreeRTOS.h"
#include "task.h"

#if ENABLE_NPU_RTOS_INTEGRATION

#include "npu_rtos_demo.h"
#include "npu_rtos_driver.h"

#ifndef NPU_RTOS_BOOT_TASK_PRIORITY
#define NPU_RTOS_BOOT_TASK_PRIORITY (tskIDLE_PRIORITY + 5U)
#endif

#ifndef NPU_RTOS_BOOT_TASK_STACK_WORDS
#define NPU_RTOS_BOOT_TASK_STACK_WORDS 2048U
#endif

static TaskHandle_t g_npu_boot_task = NULL;

/* 启动任务：初始化并拉起 NPU 示例流水线。 */
static void npu_boot_task(void *arg) {
  (void)arg;

  npu_rtos_demo_start();

  /*
   * npu_rtos_demo_start() 会创建长期运行的 reader/worker/sender 任务，
   * 本启动任务完成后可自删除。
   */
  vTaskDelete(NULL);
}

void npu_rtos_integration_start(void) {
  if (g_npu_boot_task != NULL) {
    return;
  }

  (void)xTaskCreate(npu_boot_task, "npu_boot", NPU_RTOS_BOOT_TASK_STACK_WORDS,
                    NULL, NPU_RTOS_BOOT_TASK_PRIORITY, &g_npu_boot_task);
}

/*
 * 覆盖 main.c 中的弱符号钩子。
 * 这样无需再手工改 start_task() 内部调用逻辑。
 */
void app_custom_start(void) { npu_rtos_integration_start(); }

void npu_rtos_irq_core_done_from_isr(uint32_t core_id) {
  BaseType_t higher_priority_task_woken = pdFALSE;
  npu_rtos_notify_core_done_from_isr(core_id, &higher_priority_task_woken);
#if defined(portYIELD_FROM_ISR)
  portYIELD_FROM_ISR(higher_priority_task_woken);
#elif defined(portEND_SWITCHING_ISR)
  portEND_SWITCHING_ISR(higher_priority_task_woken);
#else
  (void)higher_priority_task_woken;
#endif
}

#else

/* 关闭集成时保留空实现，保证现有工程不受影响。 */
void npu_rtos_integration_start(void) {}

void app_custom_start(void) {}

void npu_rtos_irq_core_done_from_isr(uint32_t core_id) { (void)core_id; }

#endif
