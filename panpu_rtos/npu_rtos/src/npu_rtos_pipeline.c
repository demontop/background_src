#include "npu_rtos_pipeline.h"

#include "npu_rtos_debug.h"

#include <string.h>

/* 读入/推理/发送 三阶段流水线运行状态。 */
typedef struct {
  bool initialized;
  bool running;
  npu_pipeline_config_t cfg;
  QueueHandle_t input_q;
  QueueHandle_t output_q;
  TaskHandle_t reader_task;
  TaskHandle_t worker_task;
  TaskHandle_t sender_task;
} npu_pipeline_ctx_t;

static npu_pipeline_ctx_t g_pipe;

/* 读入阶段：从外部流回调拉取输入包。 */
static void reader_task_entry(void *arg) {
  npu_input_packet_t pkt;
  (void)arg;

  while (g_pipe.running) {
    memset(&pkt, 0, sizeof(pkt));
    if (g_pipe.cfg.read_cb(&pkt, g_pipe.cfg.cb_ctx) == 0) {
      (void)xQueueSend(g_pipe.input_q, &pkt, portMAX_DELAY);
      npu_debug_push(NPU_DBG_PIPELINE_IN, pkt.frame_id, 0U,
                     (uint32_t)(pkt.input_size & 0xFFFFFFFFU), 0U);
    } else {
      vTaskDelay(pdMS_TO_TICKS(1));
    }
  }
  vTaskDelete(NULL);
}

/* 推理阶段：调用推理回调并入队输出包。 */
static void worker_task_entry(void *arg) {
  npu_input_packet_t in;
  npu_output_packet_t out;
  (void)arg;

  while (g_pipe.running) {
    if (xQueueReceive(g_pipe.input_q, &in, pdMS_TO_TICKS(10)) != pdTRUE) {
      continue;
    }

    memset(&out, 0, sizeof(out));
    out.frame_id = in.frame_id;
    out.user_ctx = in.user_ctx;
    out.status = g_pipe.cfg.infer_cb(&in, &out, g_pipe.cfg.cb_ctx);
    (void)xQueueSend(g_pipe.output_q, &out, portMAX_DELAY);
  }
  vTaskDelete(NULL);
}

/* 发送阶段：调用外部发送回调输出结果。 */
static void sender_task_entry(void *arg) {
  npu_output_packet_t out;
  (void)arg;

  while (g_pipe.running) {
    if (xQueueReceive(g_pipe.output_q, &out, pdMS_TO_TICKS(10)) != pdTRUE) {
      continue;
    }
    (void)g_pipe.cfg.send_cb(&out, g_pipe.cfg.cb_ctx);
    npu_debug_push(NPU_DBG_PIPELINE_OUT, out.frame_id, 0U, (uint32_t)out.status,
                   (uint32_t)(out.output_size & 0xFFFFFFFFU));
  }
  vTaskDelete(NULL);
}

/* 校验配置、填充默认值并创建阶段队列。 */
int npu_pipeline_init(const npu_pipeline_config_t *cfg) {
  if ((cfg == NULL) || (cfg->read_cb == NULL) || (cfg->infer_cb == NULL) ||
      (cfg->send_cb == NULL)) {
    return -1;
  }

  memset(&g_pipe, 0, sizeof(g_pipe));
  g_pipe.cfg = *cfg;

  if (g_pipe.cfg.queue_depth == 0U) {
    g_pipe.cfg.queue_depth = 16U;
  }
  if (g_pipe.cfg.reader_stack_words == 0U) {
    g_pipe.cfg.reader_stack_words = 1024U;
  }
  if (g_pipe.cfg.worker_stack_words == 0U) {
    g_pipe.cfg.worker_stack_words = 2048U;
  }
  if (g_pipe.cfg.sender_stack_words == 0U) {
    g_pipe.cfg.sender_stack_words = 1024U;
  }
  if (g_pipe.cfg.reader_priority == 0U) {
    g_pipe.cfg.reader_priority = tskIDLE_PRIORITY + 2U;
  }
  if (g_pipe.cfg.worker_priority == 0U) {
    g_pipe.cfg.worker_priority = tskIDLE_PRIORITY + 3U;
  }
  if (g_pipe.cfg.sender_priority == 0U) {
    g_pipe.cfg.sender_priority = tskIDLE_PRIORITY + 2U;
  }

  g_pipe.input_q =
      xQueueCreate(g_pipe.cfg.queue_depth, sizeof(npu_input_packet_t));
  g_pipe.output_q =
      xQueueCreate(g_pipe.cfg.queue_depth, sizeof(npu_output_packet_t));
  if ((g_pipe.input_q == NULL) || (g_pipe.output_q == NULL)) {
    npu_pipeline_deinit();
    return -1;
  }

  g_pipe.initialized = true;
  return 0;
}

/* 启动流水线的三个 FreeRTOS 任务。 */
int npu_pipeline_start(void) {
  if ((!g_pipe.initialized) || g_pipe.running) {
    return -1;
  }

  g_pipe.running = true;

  if (xTaskCreate(reader_task_entry, "npu_reader", g_pipe.cfg.reader_stack_words,
                  NULL, g_pipe.cfg.reader_priority, &g_pipe.reader_task) !=
      pdPASS) {
    g_pipe.running = false;
    return -1;
  }

  if (xTaskCreate(worker_task_entry, "npu_worker", g_pipe.cfg.worker_stack_words,
                  NULL, g_pipe.cfg.worker_priority, &g_pipe.worker_task) !=
      pdPASS) {
    g_pipe.running = false;
    return -1;
  }

  if (xTaskCreate(sender_task_entry, "npu_sender", g_pipe.cfg.sender_stack_words,
                  NULL, g_pipe.cfg.sender_priority, &g_pipe.sender_task) !=
      pdPASS) {
    g_pipe.running = false;
    return -1;
  }

  return 0;
}

/* 供各流水线循环检查的停止标志。 */
void npu_pipeline_stop(void) { g_pipe.running = false; }

/* 销毁任务和队列并重置流水线上下文。 */
void npu_pipeline_deinit(void) {
  npu_pipeline_stop();
  if (g_pipe.reader_task != NULL) {
    vTaskDelete(g_pipe.reader_task);
    g_pipe.reader_task = NULL;
  }
  if (g_pipe.worker_task != NULL) {
    vTaskDelete(g_pipe.worker_task);
    g_pipe.worker_task = NULL;
  }
  if (g_pipe.sender_task != NULL) {
    vTaskDelete(g_pipe.sender_task);
    g_pipe.sender_task = NULL;
  }
  if (g_pipe.input_q != NULL) {
    vQueueDelete(g_pipe.input_q);
    g_pipe.input_q = NULL;
  }
  if (g_pipe.output_q != NULL) {
    vQueueDelete(g_pipe.output_q);
    g_pipe.output_q = NULL;
  }
  memset(&g_pipe, 0, sizeof(g_pipe));
}
