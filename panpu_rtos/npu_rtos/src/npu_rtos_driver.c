#include "npu_rtos_driver.h"

#include <string.h>

/* 每个 NPU 核的运行状态。 */
typedef struct {
  bool busy;
  npu_operator_task_t task;
  TickType_t start_tick;
  uint64_t start_time_us;
} npu_core_state_t;

/* 驱动全局上下文：队列、调度任务与依赖记录。 */
typedef struct {
  bool initialized;
  npu_driver_config_t cfg;
  QueueHandle_t submit_q;
  QueueHandle_t result_q;
  QueueHandle_t irq_q;
  TaskHandle_t scheduler_task;

  npu_operator_task_t pending[NPU_RTOS_MAX_PENDING_TASKS];
  bool pending_used[NPU_RTOS_MAX_PENDING_TASKS];
  npu_core_state_t cores[NPU_RTOS_MAX_CORES];

  uint32_t completed_ids[NPU_RTOS_MAX_COMPLETED_TASKS];
  size_t completed_write;
  size_t completed_count;
} npu_driver_ctx_t;

static npu_driver_ctx_t g_drv;

/* 记录最近完成的任务 id，用于依赖判断。 */
static void record_completed_task(uint32_t task_id) {
  g_drv.completed_ids[g_drv.completed_write] = task_id;
  g_drv.completed_write =
      (g_drv.completed_write + 1U) % NPU_RTOS_MAX_COMPLETED_TASKS;
  if (g_drv.completed_count < NPU_RTOS_MAX_COMPLETED_TASKS) {
    g_drv.completed_count++;
  }
}

/* 在滚动完成窗口中查询指定依赖 id。 */
static bool is_task_completed(uint32_t task_id) {
  size_t count = g_drv.completed_count;
  size_t start = (g_drv.completed_write + NPU_RTOS_MAX_COMPLETED_TASKS - count) %
                 NPU_RTOS_MAX_COMPLETED_TASKS;
  size_t i;

  for (i = 0U; i < count; i++) {
    if (g_drv.completed_ids[(start + i) % NPU_RTOS_MAX_COMPLETED_TASKS] ==
        task_id) {
      return true;
    }
  }
  return false;
}

/* 校验前驱依赖任务是否全部完成。 */
static bool dependencies_ready(const npu_operator_task_t *task) {
  uint16_t i;
  if (task->dependency_count == 0U) {
    return true;
  }
  for (i = 0U; i < task->dependency_count; i++) {
    if (!is_task_completed(task->dependencies[i])) {
      return false;
    }
  }
  return true;
}

/* 向软件待调度表插入一个任务。 */
static int pending_push(const npu_operator_task_t *task) {
  uint32_t i;
  for (i = 0U; i < NPU_RTOS_MAX_PENDING_TASKS; i++) {
    if (!g_drv.pending_used[i]) {
      g_drv.pending[i] = *task;
      g_drv.pending_used[i] = true;
      return 0;
    }
  }
  return -1;
}

/* 弹出第一个依赖已满足的待调度任务。 */
static int pending_pop_ready(npu_operator_task_t *task_out) {
  uint32_t i;
  for (i = 0U; i < NPU_RTOS_MAX_PENDING_TASKS; i++) {
    if (!g_drv.pending_used[i]) {
      continue;
    }
    if (!dependencies_ready(&g_drv.pending[i])) {
      continue;
    }
    *task_out = g_drv.pending[i];
    g_drv.pending_used[i] = false;
    return 0;
  }
  return -1;
}

/* 将完成结果转发到应用结果队列。 */
static void push_result(const npu_task_result_t *res) {
  (void)xQueueSend(g_drv.result_q, res, 0);
}

/* 对 Linux/UMD 迁移过来的 auto_free 列表执行实际释放。 */
static void release_task_auto_free(const npu_operator_task_t *task,
                                   uint32_t core_id) {
  uint16_t i;

  if (task == NULL) {
    return;
  }

  for (i = 0U; i < task->auto_free_count; i++) {
    uint64_t dma_addr = task->auto_free_dma[i];
    if (dma_addr == 0ULL) {
      continue;
    }
    if (npu_rtos_release_buffer(dma_addr) != 0) {
      npu_debug_push(NPU_DBG_ERROR, task->task_id, core_id,
                     NPU_TASK_STATUS_NOT_FOUND,
                     (uint32_t)(dma_addr & 0xFFFFFFFFULL));
    }
  }
}

/* 完成一个核任务并输出结果/调试事件。 */
static void complete_core_task(uint32_t core_id, bool force_status,
                               npu_task_status_t forced) {
  npu_task_result_t res;
  npu_core_state_t *core = &g_drv.cores[core_id];
  uint64_t end_us = npu_hal_get_time_us();

  memset(&res, 0, sizeof(res));
  res.task_id = core->task.task_id;
  res.core_id = core_id;
  res.output_cpu = core->task.output_cpu;
  res.output_dma = core->task.output_dma;
  res.output_size = core->task.output_size;
  res.start_time_us = core->start_time_us;
  res.end_time_us = end_us;
  res.latency_us = end_us - core->start_time_us;
  res.user_cookie = core->task.user_cookie;

  if (!force_status) {
    if (npu_hal_fetch_result(core_id, &res) != 0) {
      res.status = NPU_TASK_STATUS_HAL_ERROR;
    }
  } else {
    res.status = forced;
  }

  if ((!force_status) && (res.status == NPU_TASK_STATUS_DONE)) {
    release_task_auto_free(&core->task, core_id);
  }

  record_completed_task(res.task_id);
  push_result(&res);
  npu_debug_push((res.status == NPU_TASK_STATUS_DONE) ? NPU_DBG_TASK_DONE
                                                      : NPU_DBG_ERROR,
                 res.task_id, core_id, (uint32_t)res.status,
                 (uint32_t)(res.latency_us & 0xFFFFFFFFU));
  /* 清空核槽位，供调度器继续分发。 */
  memset(core, 0, sizeof(*core));
}

/* 核心调度循环：收提交通知、处理中断、轮询与分发。 */
static void npu_scheduler_task(void *arg) {
  npu_operator_task_t task;
  uint32_t irq_core;
  uint32_t i;
  (void)arg;

  for (;;) {
    /* 抽干提交队列并放入待调度表。 */
    while (xQueueReceive(g_drv.submit_q, &task, 0) == pdTRUE) {
      if (pending_push(&task) != 0) {
        npu_task_result_t fail;
        memset(&fail, 0, sizeof(fail));
        fail.task_id = task.task_id;
        fail.status = NPU_TASK_STATUS_OOM;
        fail.output_dma = task.output_dma;
        fail.output_size = task.output_size;
        fail.user_cookie = task.user_cookie;
        push_result(&fail);
        npu_debug_push(NPU_DBG_ERROR, task.task_id, 0U, fail.status, 0U);
      } else {
        npu_debug_push(NPU_DBG_TASK_SUBMIT, task.task_id, 0U,
                       task.dependency_count, 0U);
      }
    }

    /* 优先处理中断通知，降低结果延迟。 */
    while (xQueueReceive(g_drv.irq_q, &irq_core, 0) == pdTRUE) {
      if ((irq_core < g_drv.cfg.core_count) && g_drv.cores[irq_core].busy) {
        complete_core_task(irq_core, false, NPU_TASK_STATUS_DONE);
      }
    }

    /* 对忙核进行轮询，兼容无完成中断路径的平台。 */
    for (i = 0U; i < g_drv.cfg.core_count; i++) {
      bool done = false;
      npu_core_state_t *core = &g_drv.cores[i];
      if (!core->busy) {
        continue;
      }

      if ((npu_hal_poll_done(i, &done) == 0) && done) {
        complete_core_task(i, false, NPU_TASK_STATUS_DONE);
        continue;
      }

      if ((core->task.deadline_ticks > 0U) &&
          ((xTaskGetTickCount() - core->start_tick) > core->task.deadline_ticks)) {
        (void)npu_hal_reset_core(i);
        npu_debug_push(NPU_DBG_TASK_TIMEOUT, core->task.task_id, i, 0U, 0U);
        complete_core_task(i, true, NPU_TASK_STATUS_TIMEOUT);
      }
    }

    /* 将依赖满足任务分发到空闲核。 */
    for (i = 0U; i < g_drv.cfg.core_count; i++) {
      npu_core_state_t *core = &g_drv.cores[i];
      if (core->busy) {
        continue;
      }
      if (pending_pop_ready(&task) != 0) {
        break;
      }

      if (npu_hal_start(i, &task) != 0) {
        npu_task_result_t fail;
        memset(&fail, 0, sizeof(fail));
        fail.task_id = task.task_id;
        fail.core_id = i;
        fail.status = NPU_TASK_STATUS_HAL_ERROR;
        fail.output_dma = task.output_dma;
        fail.output_size = task.output_size;
        fail.user_cookie = task.user_cookie;
        record_completed_task(task.task_id);
        push_result(&fail);
        npu_debug_push(NPU_DBG_ERROR, task.task_id, i, fail.status, 0U);
        continue;
      }

      core->busy = true;
      core->task = task;
      core->start_tick = xTaskGetTickCount();
      core->start_time_us = npu_hal_get_time_us();
      npu_debug_push(NPU_DBG_TASK_DISPATCH, task.task_id, i, task.group, 0U);
    }

    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

/* 初始化内存/调试/HAL 资源并创建调度任务。 */
int npu_rtos_driver_init(const npu_driver_config_t *cfg) {
  npu_driver_config_t local;

  if ((cfg == NULL) || (cfg->mem_cfg.pool_cpu_base == NULL) ||
      (cfg->mem_cfg.pool_size == 0U)) {
    return -1;
  }

  memset(&g_drv, 0, sizeof(g_drv));
  local = *cfg;
  if ((local.core_count == 0U) || (local.core_count > NPU_RTOS_MAX_CORES)) {
    local.core_count = 1U;
  }
  if (local.submit_queue_len == 0U) {
    local.submit_queue_len = 128U;
  }
  if (local.result_queue_len == 0U) {
    local.result_queue_len = 128U;
  }
  if (local.scheduler_task_stack_words == 0U) {
    local.scheduler_task_stack_words = 2048U;
  }
  if (local.scheduler_task_priority == 0U) {
    local.scheduler_task_priority = tskIDLE_PRIORITY + 4U;
  }
  g_drv.cfg = local;

  if (npu_mem_init(&local.mem_cfg) != 0) {
    return -1;
  }
  if (npu_debug_init() != 0) {
    npu_mem_deinit();
    return -1;
  }
  if (npu_hal_init(local.core_count) != 0) {
    npu_debug_deinit();
    npu_mem_deinit();
    return -1;
  }
  if (npu_board_irq_init(local.core_count) != 0) {
    npu_hal_deinit();
    npu_debug_deinit();
    npu_mem_deinit();
    return -1;
  }

  g_drv.submit_q =
      xQueueCreate(local.submit_queue_len, sizeof(npu_operator_task_t));
  g_drv.result_q = xQueueCreate(local.result_queue_len, sizeof(npu_task_result_t));
  g_drv.irq_q = xQueueCreate(local.core_count * 4U, sizeof(uint32_t));
  if ((g_drv.submit_q == NULL) || (g_drv.result_q == NULL) ||
      (g_drv.irq_q == NULL)) {
    npu_rtos_driver_deinit();
    return -1;
  }

  if (xTaskCreate(npu_scheduler_task, "npu_sched",
                  local.scheduler_task_stack_words, NULL,
                  local.scheduler_task_priority,
                  &g_drv.scheduler_task) != pdPASS) {
    npu_rtos_driver_deinit();
    return -1;
  }

  g_drv.initialized = true;
  return 0;
}

/* 销毁调度任务、队列及后端模块。 */
void npu_rtos_driver_deinit(void) {
  if (g_drv.scheduler_task != NULL) {
    vTaskDelete(g_drv.scheduler_task);
    g_drv.scheduler_task = NULL;
  }
  if (g_drv.submit_q != NULL) {
    vQueueDelete(g_drv.submit_q);
    g_drv.submit_q = NULL;
  }
  if (g_drv.result_q != NULL) {
    vQueueDelete(g_drv.result_q);
    g_drv.result_q = NULL;
  }
  if (g_drv.irq_q != NULL) {
    vQueueDelete(g_drv.irq_q);
    g_drv.irq_q = NULL;
  }
  npu_board_irq_deinit(g_drv.cfg.core_count);
  npu_hal_deinit();
  npu_debug_deinit();
  npu_mem_deinit();
  memset(&g_drv, 0, sizeof(g_drv));
}

/* 向调度输入队列提交单个算子任务。 */
int npu_rtos_submit_task(const npu_operator_task_t *task, TickType_t timeout) {
  if ((!g_drv.initialized) || (task == NULL) ||
      (task->dependency_count > NPU_RTOS_MAX_DEPENDENCIES)) {
    return -1;
  }
  return (xQueueSend(g_drv.submit_q, task, timeout) == pdTRUE) ? 0 : -1;
}

/* 从调度输出队列等待一个完成结果。 */
int npu_rtos_wait_result(npu_task_result_t *result, TickType_t timeout) {
  if ((!g_drv.initialized) || (result == NULL)) {
    return -1;
  }
  return (xQueueReceive(g_drv.result_q, result, timeout) == pdTRUE) ? 0 : -1;
}

/* 结果读取接口的非阻塞版本。 */
int npu_rtos_try_get_result(npu_task_result_t *result) {
  return npu_rtos_wait_result(result, 0U);
}

/* 从 RTOS 内存池分配 DMA 可用缓冲区。 */
int npu_rtos_create_buffer(size_t size, npu_buffer_t *out) {
  return npu_mem_alloc(size, out);
}

/* 按 DMA 基地址释放缓冲区。 */
int npu_rtos_release_buffer(uint64_t dma_addr) {
  return npu_mem_free(dma_addr);
}

/* 将调试环事件读到用户提供的数组。 */
size_t npu_rtos_fetch_debug(npu_debug_event_t *out, size_t max_count) {
  return npu_debug_fetch(out, max_count);
}

/* ISR 桥接：通知调度器某个核已完成。 */
void npu_rtos_notify_core_done_from_isr(uint32_t core_id,
                                        BaseType_t *pxHigherPriorityTaskWoken) {
  if ((g_drv.initialized) && (g_drv.irq_q != NULL)) {
    (void)xQueueSendFromISR(g_drv.irq_q, &core_id, pxHigherPriorityTaskWoken);
  }
}
