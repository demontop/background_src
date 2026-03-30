#include "npu_rtos_pipeline.h"
#include "npu_rtos_demo.h"

#include "npu_runtime_service.h"
#include "npu_rtos_hal.h"
#include "npu_soc_board.h"

#include <string.h>

/* 运行时上下文：输入缓冲和简单帧计数。 */
typedef struct {
  uint32_t frame_id;
  npu_buffer_t input_buffer;
  bool ready;
} demo_ctx_t;

static demo_ctx_t g_demo;

/* 释放 demo 启动过程中申请的持久缓冲。 */
static void release_demo_resources(demo_ctx_t *demo) {
  if (demo == NULL) {
    return;
  }

  if (demo->input_buffer.dma_addr != 0ULL) {
    (void)npu_rtos_release_buffer(demo->input_buffer.dma_addr);
    memset(&demo->input_buffer, 0, sizeof(demo->input_buffer));
  }
}

/* 选择默认图输入大小；优先使用当前模型第一个输入算子的 fmap 大小。 */
static size_t default_input_size(void) {
  const npu_model_bundle_t *model = npu_runtime_service_get_model();
  size_t i;

  if ((model == NULL) || (model->ops == NULL) || (model->op_count == 0U)) {
    return 0U;
  }

  for (i = 0U; i < model->op_count; i++) {
    if (model->ops[i].if_input) {
      if (model->ops[i].hex_fmap_size != 0U) {
        return model->ops[i].hex_fmap_size;
      }
      return model->ops[i].output_size;
    }
  }

  return model->ops[0].hex_fmap_size;
}

/* 预留一个持久输入缓冲，方便后续替换成摄像头/PCIe 收包。 */
static int prepare_input_buffer(demo_ctx_t *demo) {
  size_t input_size;

  if (demo == NULL) {
    return -1;
  }

  input_size = default_input_size();
  if (input_size == 0U) {
    return -1;
  }

  if (npu_rtos_create_buffer(input_size, &demo->input_buffer) != 0) {
    return -1;
  }

  memset(demo->input_buffer.cpu_addr, 0, demo->input_buffer.size);
  npu_board_dcache_flush((uintptr_t)demo->input_buffer.cpu_addr,
                         demo->input_buffer.size);
  return 0;
}

/* 示例读取回调：先用固定图样填充输入，后续可替换为真实流输入。 */
static int demo_read_cb(npu_input_packet_t *pkt, void *ctx) {
  demo_ctx_t *demo = (demo_ctx_t *)ctx;

  if ((pkt == NULL) || (demo == NULL) || !demo->ready) {
    return -1;
  }

  demo->frame_id++;
  memset(demo->input_buffer.cpu_addr, (int)(demo->frame_id & 0xFFU),
         demo->input_buffer.size);
  npu_board_dcache_flush((uintptr_t)demo->input_buffer.cpu_addr,
                         demo->input_buffer.size);

  pkt->frame_id = demo->frame_id;
  pkt->input_dma = demo->input_buffer.dma_addr;
  pkt->input_size = demo->input_buffer.size;
  pkt->user_ctx = NULL;

  vTaskDelay(pdMS_TO_TICKS(2));
  return 0;
}

/* 真实推理回调：通过 RTOS 图执行器提交整张离线算子图。 */
static int demo_infer_cb(const npu_input_packet_t *in, npu_output_packet_t *out,
                         void *ctx) {
  demo_ctx_t *demo = (demo_ctx_t *)ctx;
  npu_infer_result_t res;

  if ((in == NULL) || (out == NULL) || (demo == NULL) || !demo->ready) {
    return -1;
  }

  memset(&res, 0, sizeof(res));
  if (npu_runtime_service_run((uint32_t)(in->frame_id << 8),
                              (uintptr_t)demo->input_buffer.cpu_addr, in->input_dma,
                              in->input_size, &res) != 0) {
    out->output_dma = 0ULL;
    out->output_size = 0U;
    return -1;
  }

  out->output_dma = res.output_dma;
  out->output_size = res.output_size;
  return res.status;
}

/* 示例发送回调：交付包里先释放最终输出，避免堆积占满共享池。 */
static int demo_send_cb(const npu_output_packet_t *pkt, void *ctx) {
  (void)ctx;

  if (pkt == NULL) {
    return -1;
  }

  if ((pkt->output_dma != 0ULL) && (pkt->output_size != 0U)) {
    (void)npu_rtos_release_buffer(pkt->output_dma);
  }
  return 0;
}

/* 使用本地化模型包启动 RTOS NPU 流水线。 */
void npu_rtos_demo_start(void) {
  npu_pipeline_config_t pipe_cfg;

  memset(&g_demo, 0, sizeof(g_demo));
  memset(&pipe_cfg, 0, sizeof(pipe_cfg));

  if (npu_runtime_service_init_default() != 0) {
    return;
  }

  if (prepare_input_buffer(&g_demo) != 0) {
    release_demo_resources(&g_demo);
    npu_runtime_service_deinit();
    memset(&g_demo, 0, sizeof(g_demo));
    return;
  }
  g_demo.ready = true;

  pipe_cfg.read_cb = demo_read_cb;
  pipe_cfg.infer_cb = demo_infer_cb;
  pipe_cfg.send_cb = demo_send_cb;
  pipe_cfg.cb_ctx = &g_demo;
  pipe_cfg.queue_depth = 16U;
  pipe_cfg.reader_priority = tskIDLE_PRIORITY + 2U;
  pipe_cfg.worker_priority = tskIDLE_PRIORITY + 3U;
  pipe_cfg.sender_priority = tskIDLE_PRIORITY + 2U;
  pipe_cfg.reader_stack_words = 1024U;
  pipe_cfg.worker_stack_words = 2048U;
  pipe_cfg.sender_stack_words = 1024U;

  if ((npu_pipeline_init(&pipe_cfg) != 0) || (npu_pipeline_start() != 0)) {
    npu_pipeline_deinit();
    release_demo_resources(&g_demo);
    npu_runtime_service_deinit();
    memset(&g_demo, 0, sizeof(g_demo));
  }
}
