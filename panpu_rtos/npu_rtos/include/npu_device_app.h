#ifndef NPU_RTOS_DEVICE_APP_H
#define NPU_RTOS_DEVICE_APP_H

#include "common.h"
#include "npu_rtos_port.h"

typedef int (*npu_task_fetch_cb)(struct App_Task *task, void *ctx);
typedef int (*npu_task_push_cb)(struct App_Task *task, void *ctx);

typedef struct {
  npu_task_fetch_cb fetch_cb;
  npu_task_push_cb push_cb;
  void *cb_ctx;
  UBaseType_t queue_depth;
  uint16_t reader_stack_words;
  uint16_t worker_stack_words;
  uint16_t sender_stack_words;
  UBaseType_t reader_priority;
  UBaseType_t worker_priority;
  UBaseType_t sender_priority;
  uint32_t job_id_base;
  uint32_t job_id_stride;
  bool auto_release_after_push;
} npu_device_app_config_t;

int npu_device_app_init(const npu_device_app_config_t *cfg);
int npu_device_app_start(void);
void npu_device_app_stop(void);
void npu_device_app_deinit(void);

int npu_device_app_submit(const struct App_Task *task, TickType_t timeout);
int npu_device_app_wait_result(struct App_Task *task, TickType_t timeout);
int npu_device_app_process(struct App_Task *task, uint32_t job_id_base);
void npu_device_app_release_result(struct App_Task *task);

#endif /* NPU_RTOS_DEVICE_APP_H */
