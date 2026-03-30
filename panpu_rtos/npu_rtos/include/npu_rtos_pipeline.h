#ifndef NPU_RTOS_PIPELINE_H
#define NPU_RTOS_PIPELINE_H

#include "npu_rtos_driver.h"

/* 读入阶段产出的输入数据包。 */
typedef struct {
  uint32_t frame_id;
  uint64_t input_dma;
  size_t input_size;
  void *user_ctx;
} npu_input_packet_t;

/* 推理阶段产出、发送阶段消费的输出数据包。 */
typedef struct {
  uint32_t frame_id;
  int status;
  uint64_t output_dma;
  size_t output_size;
  void *user_ctx;
} npu_output_packet_t;

/* 流水线阶段回调函数签名。 */
typedef int (*npu_stream_read_cb)(npu_input_packet_t *pkt, void *ctx);
typedef int (*npu_infer_cb)(const npu_input_packet_t *in, npu_output_packet_t *out,
                            void *ctx);
typedef int (*npu_stream_send_cb)(const npu_output_packet_t *pkt, void *ctx);

/* 三阶段流水线任务的运行时配置。 */
typedef struct {
  npu_stream_read_cb read_cb;
  npu_infer_cb infer_cb;
  npu_stream_send_cb send_cb;
  void *cb_ctx;
  UBaseType_t queue_depth;
  uint16_t reader_stack_words;
  uint16_t worker_stack_words;
  uint16_t sender_stack_words;
  UBaseType_t reader_priority;
  UBaseType_t worker_priority;
  UBaseType_t sender_priority;
} npu_pipeline_config_t;

/* 流水线生命周期接口。 */
int npu_pipeline_init(const npu_pipeline_config_t *cfg);
int npu_pipeline_start(void);
void npu_pipeline_stop(void);
void npu_pipeline_deinit(void);

#endif /* NPU_RTOS_PIPELINE_H */
