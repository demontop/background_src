#include "RuntimeLib.h"

#include "npu_rtos_driver.h"
#include "npu_rtos_hal.h"

#include <string.h>

/* 为按 job_id 等待结果保留一个本地完成结果缓存。 */
typedef struct {
  bool initialized;
  SemaphoreHandle_t lock;
  npu_task_result_t cache[NPU_RTOS_MAX_COMPLETED_TASKS];
  bool cache_used[NPU_RTOS_MAX_COMPLETED_TASKS];
} npu_runtime_api_ctx_t;

static npu_runtime_api_ctx_t g_runtime_api;

static int runtime_api_ensure_init(void) {
  if (g_runtime_api.initialized) {
    return 0;
  }

  memset(&g_runtime_api, 0, sizeof(g_runtime_api));
  g_runtime_api.lock = xSemaphoreCreateMutex();
  if (g_runtime_api.lock == NULL) {
    return -1;
  }
  g_runtime_api.initialized = true;
  return 0;
}

/* 把非目标 job 的完成结果暂存起来，供后续按 ID 读取。 */
static void runtime_api_cache_push(const npu_task_result_t *result) {
  uint32_t i;

  for (i = 0U; i < NPU_RTOS_MAX_COMPLETED_TASKS; i++) {
    if (!g_runtime_api.cache_used[i]) {
      g_runtime_api.cache[i] = *result;
      g_runtime_api.cache_used[i] = true;
      return;
    }
  }

  g_runtime_api.cache[0] = *result;
  g_runtime_api.cache_used[0] = true;
}

/* 优先从缓存中命中指定 job_id，避免被乱序完成结果打散。 */
static int runtime_api_cache_pop(uint32_t job_id, npu_task_result_t *result) {
  uint32_t i;

  for (i = 0U; i < NPU_RTOS_MAX_COMPLETED_TASKS; i++) {
    if (!g_runtime_api.cache_used[i]) {
      continue;
    }
    if (g_runtime_api.cache[i].task_id != job_id) {
      continue;
    }
    *result = g_runtime_api.cache[i];
    g_runtime_api.cache_used[i] = false;
    memset(&g_runtime_api.cache[i], 0, sizeof(g_runtime_api.cache[i]));
    return 0;
  }

  return -1;
}

/* 对齐 Linux ioctl WAIT_JOB 语义：按 job_id 阻塞等待指定任务完成。 */
static int runtime_api_wait_job(uint32_t job_id, TickType_t timeout,
                                npu_task_result_t *result) {
  TickType_t start_tick = 0U;

  if ((result == NULL) || (runtime_api_ensure_init() != 0)) {
    return -1;
  }
  if (xSemaphoreTake(g_runtime_api.lock, timeout) != pdTRUE) {
    return -1;
  }

  if (runtime_api_cache_pop(job_id, result) == 0) {
    (void)xSemaphoreGive(g_runtime_api.lock);
    return 0;
  }

  if (timeout != portMAX_DELAY) {
    start_tick = xTaskGetTickCount();
  }

  for (;;) {
    TickType_t wait_slice = timeout;
    npu_task_result_t hit;

    if (timeout != portMAX_DELAY) {
      TickType_t elapsed = xTaskGetTickCount() - start_tick;
      if (elapsed >= timeout) {
        (void)xSemaphoreGive(g_runtime_api.lock);
        return -1;
      }
      wait_slice = timeout - elapsed;
      if (wait_slice == 0U) {
        wait_slice = 1U;
      }
    }

    if (npu_rtos_wait_result(&hit, wait_slice) != 0) {
      (void)xSemaphoreGive(g_runtime_api.lock);
      return -1;
    }

    if (hit.task_id == job_id) {
      *result = hit;
      (void)xSemaphoreGive(g_runtime_api.lock);
      return 0;
    }

    runtime_api_cache_push(&hit);
  }
}

int ReadResult(int fd, struct npu_job_result *result) {
  npu_task_result_t hit;
  uint64_t *host_dma;
  (void)fd;

  if ((result == NULL) || (result->host_buf == NULL)) {
    return -1;
  }

  if (runtime_api_wait_job(result->job_id, pdMS_TO_TICKS(5000), &hit) != 0) {
    return -1;
  }

  result->status = (int)hit.status;
  result->output_size = hit.output_size;
  host_dma = (uint64_t *)result->host_buf;
  *host_dma = hit.output_dma;
  return 0;
}

int SubmitJob2runlist(int fd, struct npu_job_desc *job_desc, int event_num,
                      int *event_list) {
  npu_operator_task_t task;
  int dep_count = event_num;
  int i;
  (void)fd;

  if ((job_desc == NULL) || (job_desc->instructions_pa == NULL) ||
      (job_desc->output_buf_pa == NULL) || (job_desc->instruction_size == 0U) ||
      (job_desc->output_size == 0U)) {
    return -1;
  }

  memset(&task, 0, sizeof(task));
  task.task_id = job_desc->job_id;
  task.instruction_cpu = (uintptr_t)job_desc->instructions_va;
  task.instruction_dma = (uint64_t)(uintptr_t)job_desc->instructions_pa;
  task.image_dma_base = task.instruction_dma - (uint64_t)(uintptr_t)job_desc->instructions_va;
  task.instruction_size = job_desc->instruction_size;
  task.input_cpu = (uintptr_t)job_desc->input_data_va;
  task.input_dma = (uint64_t)(uintptr_t)job_desc->input_data_pa;
  task.input_size = job_desc->input_size;
  task.output_cpu = (uintptr_t)job_desc->output_buf_va;
  task.output_dma = (uint64_t)(uintptr_t)job_desc->output_buf_pa;
  task.output_size = job_desc->output_size;
  task.group = (uint16_t)job_desc->group;
  task.deadline_ticks = 0U;

  if (dep_count < 0) {
    dep_count = 0;
  }
  if (dep_count > (int)NPU_RTOS_MAX_DEPENDENCIES) {
    dep_count = (int)NPU_RTOS_MAX_DEPENDENCIES;
  }

  task.dependency_count = (uint16_t)dep_count;
  for (i = 0; i < dep_count; i++) {
    task.dependencies[i] = (uint32_t)event_list[i];
  }

  if (job_desc->auto_free_paddr != 0ULL) {
    task.auto_free_count = 1U;
    task.auto_free_dma[0] = (uint64_t)job_desc->auto_free_paddr;
  }

  return npu_rtos_submit_task(&task, portMAX_DELAY);
}

struct buffer *CreateBuffer(int fd, int flag, size_t size, void *host_ptr) {
  npu_buffer_t alloc;
  struct buffer *buf;
  (void)fd;

  if ((size == 0U) || (runtime_api_ensure_init() != 0)) {
    return NULL;
  }
  if (npu_rtos_create_buffer(size, &alloc) != 0) {
    return NULL;
  }

  if ((flag == MEM_COPY_HOST_PTR) && (host_ptr != NULL)) {
    memcpy(alloc.cpu_addr, host_ptr, size);
    npu_board_dcache_flush((uintptr_t)alloc.cpu_addr, alloc.size);
  }

  buf = (struct buffer *)pvPortMalloc(sizeof(*buf));
  if (buf == NULL) {
    (void)npu_rtos_release_buffer(alloc.dma_addr);
    return NULL;
  }

  buf->vaddr = (size_t *)alloc.cpu_addr;
  buf->paddr = (size_t *)(uintptr_t)alloc.dma_addr;
  buf->size = alloc.size;
  return buf;
}

int FreeBuffer(int fd, struct buffer *buf) {
  uint64_t dma_addr;
  int ret;
  (void)fd;

  if (buf == NULL) {
    return -1;
  }

  dma_addr = (uint64_t)(uintptr_t)buf->paddr;
  ret = npu_rtos_release_buffer(dma_addr);
  vPortFree(buf);
  return ret;
}
