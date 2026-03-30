#include "npu_device_app.h"

#include "net.h"
#include "npu_runtime_service.h"

#include <string.h>

typedef struct {
  bool initialized;
  bool running;
  npu_device_app_config_t cfg;
  QueueHandle_t raw_q;
  QueueHandle_t result_q;
  TaskHandle_t reader_task;
  TaskHandle_t worker_task;
  TaskHandle_t sender_task;
} npu_device_app_ctx_t;

static npu_device_app_ctx_t g_app;

static void reader_task_entry(void *arg) {
  struct App_Task task;
  (void)arg;

  while (g_app.running) {
    memset(&task, 0, sizeof(task));
    if ((g_app.cfg.fetch_cb != NULL) &&
        (g_app.cfg.fetch_cb(&task, g_app.cfg.cb_ctx) == 0)) {
      (void)xQueueSend(g_app.raw_q, &task, portMAX_DELAY);
    } else {
      vTaskDelay(pdMS_TO_TICKS(1));
    }
  }

  vTaskDelete(NULL);
}

static void fill_task_result(struct App_Task *task, const Net_Result *result) {
  if ((task == NULL) || (result == NULL)) {
    return;
  }

  task->result_paddr = (dma_addr_t)result->paddr;
  task->result_vaddr = result->vaddr;
  task->result_size = result->size;
}

static void worker_task_entry(void *arg) {
  struct App_Task task;
  Net_Result result;
  (void)arg;

  while (g_app.running) {
    if (xQueueReceive(g_app.raw_q, &task, pdMS_TO_TICKS(10)) != pdTRUE) {
      continue;
    }

    memset(&result, 0, sizeof(result));
    result = Net1(0, (int)(g_app.cfg.job_id_base +
                           ((uint32_t)task.index * g_app.cfg.job_id_stride)),
                  &task.info);
    fill_task_result(&task, &result);
    (void)xQueueSend(g_app.result_q, &task, portMAX_DELAY);
  }

  vTaskDelete(NULL);
}

static void sender_task_entry(void *arg) {
  struct App_Task task;
  (void)arg;

  while (g_app.running) {
    if (xQueueReceive(g_app.result_q, &task, pdMS_TO_TICKS(10)) != pdTRUE) {
      continue;
    }

    if (g_app.cfg.push_cb != NULL) {
      (void)g_app.cfg.push_cb(&task, g_app.cfg.cb_ctx);
    }
    if (g_app.cfg.auto_release_after_push && (task.result_paddr != 0ULL)) {
      npu_device_app_release_result(&task);
    }
  }

  vTaskDelete(NULL);
}

int npu_device_app_init(const npu_device_app_config_t *cfg) {
  if (cfg == NULL) {
    return -1;
  }

  memset(&g_app, 0, sizeof(g_app));
  g_app.cfg = *cfg;
  if (g_app.cfg.queue_depth == 0U) {
    g_app.cfg.queue_depth = RBUF_SIZE;
  }
  if (g_app.cfg.reader_stack_words == 0U) {
    g_app.cfg.reader_stack_words = 1024U;
  }
  if (g_app.cfg.worker_stack_words == 0U) {
    g_app.cfg.worker_stack_words = 2048U;
  }
  if (g_app.cfg.sender_stack_words == 0U) {
    g_app.cfg.sender_stack_words = 1024U;
  }
  if (g_app.cfg.reader_priority == 0U) {
    g_app.cfg.reader_priority = tskIDLE_PRIORITY + 2U;
  }
  if (g_app.cfg.worker_priority == 0U) {
    g_app.cfg.worker_priority = tskIDLE_PRIORITY + 3U;
  }
  if (g_app.cfg.sender_priority == 0U) {
    g_app.cfg.sender_priority = tskIDLE_PRIORITY + 2U;
  }
  if (g_app.cfg.job_id_stride == 0U) {
    g_app.cfg.job_id_stride = 0x100U;
  }

  if (npu_runtime_service_init_default() != 0) {
    return -1;
  }

  g_app.raw_q = xQueueCreate(g_app.cfg.queue_depth, sizeof(struct App_Task));
  g_app.result_q = xQueueCreate(g_app.cfg.queue_depth, sizeof(struct App_Task));
  if ((g_app.raw_q == NULL) || (g_app.result_q == NULL)) {
    npu_device_app_deinit();
    return -1;
  }

  g_app.initialized = true;
  return 0;
}

int npu_device_app_start(void) {
  if ((!g_app.initialized) || g_app.running) {
    return -1;
  }

  g_app.running = true;

  if (g_app.cfg.fetch_cb != NULL) {
    if (xTaskCreate(reader_task_entry, "npu_app_r", g_app.cfg.reader_stack_words,
                    NULL, g_app.cfg.reader_priority,
                    &g_app.reader_task) != pdPASS) {
      npu_device_app_deinit();
      return -1;
    }
  }

  if (xTaskCreate(worker_task_entry, "npu_app_w", g_app.cfg.worker_stack_words,
                  NULL, g_app.cfg.worker_priority,
                  &g_app.worker_task) != pdPASS) {
    npu_device_app_deinit();
    return -1;
  }

  if (g_app.cfg.push_cb != NULL) {
    if (xTaskCreate(sender_task_entry, "npu_app_s", g_app.cfg.sender_stack_words,
                    NULL, g_app.cfg.sender_priority,
                    &g_app.sender_task) != pdPASS) {
      npu_device_app_deinit();
      return -1;
    }
  }

  return 0;
}

void npu_device_app_stop(void) { g_app.running = false; }

void npu_device_app_deinit(void) {
  npu_device_app_stop();

  if (g_app.reader_task != NULL) {
    vTaskDelete(g_app.reader_task);
    g_app.reader_task = NULL;
  }
  if (g_app.worker_task != NULL) {
    vTaskDelete(g_app.worker_task);
    g_app.worker_task = NULL;
  }
  if (g_app.sender_task != NULL) {
    vTaskDelete(g_app.sender_task);
    g_app.sender_task = NULL;
  }
  if (g_app.raw_q != NULL) {
    vQueueDelete(g_app.raw_q);
    g_app.raw_q = NULL;
  }
  if (g_app.result_q != NULL) {
    vQueueDelete(g_app.result_q);
    g_app.result_q = NULL;
  }

  memset(&g_app, 0, sizeof(g_app));
}

int npu_device_app_submit(const struct App_Task *task, TickType_t timeout) {
  if ((!g_app.initialized) || (task == NULL) || (g_app.raw_q == NULL)) {
    return -1;
  }

  return (xQueueSend(g_app.raw_q, task, timeout) == pdTRUE) ? 0 : -1;
}

int npu_device_app_wait_result(struct App_Task *task, TickType_t timeout) {
  if ((!g_app.initialized) || (task == NULL) || (g_app.result_q == NULL) ||
      (g_app.cfg.push_cb != NULL)) {
    return -1;
  }

  return (xQueueReceive(g_app.result_q, task, timeout) == pdTRUE) ? 0 : -1;
}

int npu_device_app_process(struct App_Task *task, uint32_t job_id_base) {
  Net_Result result;

  if (task == NULL) {
    return -1;
  }

  memset(&result, 0, sizeof(result));
  result = Net1(0, (int)job_id_base, &task->info);
  fill_task_result(task, &result);
  return (task->result_paddr != 0ULL) ? 0 : -1;
}

void npu_device_app_release_result(struct App_Task *task) {
  if ((task == NULL) || (task->result_paddr == 0ULL)) {
    return;
  }

  (void)npu_runtime_service_release_output((uint64_t)task->result_paddr);
  task->result_paddr = 0ULL;
  task->result_vaddr = 0U;
  task->result_size = 0U;
}
