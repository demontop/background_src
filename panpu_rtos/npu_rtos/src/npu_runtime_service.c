#include "npu_runtime_service.h"

#include "npu_rtos_driver.h"
#include "npu_rtos_hal.h"
#include "npu_soc_board.h"

#include <string.h>

typedef struct {
  bool initialized;
  bool driver_ready;
  SemaphoreHandle_t lock;
  const npu_model_bundle_t *model;
  npu_buffer_t model_image;
} npu_runtime_service_ctx_t;

static npu_runtime_service_ctx_t g_runtime;

static void runtime_release_model_locked(void) {
  if (g_runtime.model_image.dma_addr != 0ULL) {
    (void)npu_rtos_release_buffer(g_runtime.model_image.dma_addr);
    memset(&g_runtime.model_image, 0, sizeof(g_runtime.model_image));
  }
  g_runtime.model = NULL;
}

static int runtime_ensure_lock(void) {
  if (g_runtime.lock != NULL) {
    return 0;
  }

  g_runtime.lock = xSemaphoreCreateMutex();
  if (g_runtime.lock == NULL) {
    return -1;
  }

  return 0;
}

static int runtime_ensure_driver_locked(void) {
  npu_driver_config_t drv_cfg;

  if (g_runtime.driver_ready) {
    return 0;
  }

  memset(&drv_cfg, 0, sizeof(drv_cfg));
  drv_cfg.core_count = NPU_SOC_CORE_COUNT;
  drv_cfg.submit_queue_len = 128U;
  drv_cfg.result_queue_len = 128U;
  drv_cfg.scheduler_task_priority = tskIDLE_PRIORITY + 4U;
  drv_cfg.scheduler_task_stack_words = 2048U;
  drv_cfg.mem_cfg.pool_cpu_base = (void *)(uintptr_t)NPU_SOC_DDR_BASE;
  drv_cfg.mem_cfg.pool_dma_base = NPU_SOC_DDR_BASE;
  drv_cfg.mem_cfg.pool_size = (size_t)NPU_SOC_DDR_POOL_SIZE;

  if (npu_rtos_driver_init(&drv_cfg) != 0) {
    return -1;
  }

  g_runtime.driver_ready = true;
  return 0;
}

static int runtime_load_model_locked(const npu_model_bundle_t *model) {
  if ((model == NULL) || (model->image == NULL) || (model->image_size == 0U) ||
      (model->ops == NULL) || (model->op_count == 0U)) {
    return -1;
  }

  if ((g_runtime.model == model) && (g_runtime.model_image.dma_addr != 0ULL)) {
    return 0;
  }

  runtime_release_model_locked();
  if (npu_rtos_create_buffer(model->image_size, &g_runtime.model_image) != 0) {
    return -1;
  }

  memcpy(g_runtime.model_image.cpu_addr, model->image, model->image_size);
  npu_board_dcache_flush((uintptr_t)g_runtime.model_image.cpu_addr,
                         g_runtime.model_image.size);
  g_runtime.model = model;
  return 0;
}

int npu_runtime_service_init(const npu_model_bundle_t *model) {
  const npu_model_bundle_t *target_model = model;

  if (target_model == NULL) {
    target_model = npu_model_get_default_bundle();
  }

  if (runtime_ensure_lock() != 0) {
    return -1;
  }
  if (xSemaphoreTake(g_runtime.lock, portMAX_DELAY) != pdTRUE) {
    return -1;
  }

  if ((runtime_ensure_driver_locked() != 0) ||
      (runtime_load_model_locked(target_model) != 0)) {
    (void)xSemaphoreGive(g_runtime.lock);
    return -1;
  }

  g_runtime.initialized = true;
  (void)xSemaphoreGive(g_runtime.lock);
  return 0;
}

int npu_runtime_service_init_default(void) {
  return npu_runtime_service_init(npu_model_get_default_bundle());
}

void npu_runtime_service_deinit(void) {
  if (g_runtime.lock == NULL) {
    memset(&g_runtime, 0, sizeof(g_runtime));
    return;
  }

  if (xSemaphoreTake(g_runtime.lock, portMAX_DELAY) == pdTRUE) {
    runtime_release_model_locked();
    if (g_runtime.driver_ready) {
      npu_rtos_driver_deinit();
      g_runtime.driver_ready = false;
    }
    g_runtime.initialized = false;
    (void)xSemaphoreGive(g_runtime.lock);
  }

  if (g_runtime.lock != NULL) {
    vSemaphoreDelete(g_runtime.lock);
  }
  memset(&g_runtime, 0, sizeof(g_runtime));
}

bool npu_runtime_service_is_ready(void) {
  return g_runtime.driver_ready && (g_runtime.model != NULL) &&
         (g_runtime.model_image.dma_addr != 0ULL);
}

const npu_model_bundle_t *npu_runtime_service_get_model(void) {
  if (g_runtime.model != NULL) {
    return g_runtime.model;
  }
  return npu_model_get_default_bundle();
}

int npu_runtime_service_run(uint32_t job_id_base, uintptr_t input_cpu,
                            uint64_t input_dma, size_t input_size,
                            npu_infer_result_t *result) {
  npu_infer_request_t req;
  const npu_model_bundle_t *model;
  npu_buffer_t model_image;

  if ((result == NULL) || (input_dma == 0ULL) || (input_size == 0U)) {
    return -1;
  }
  if (!npu_runtime_service_is_ready() &&
      (npu_runtime_service_init_default() != 0)) {
    return -1;
  }
  if (xSemaphoreTake(g_runtime.lock, portMAX_DELAY) != pdTRUE) {
    return -1;
  }

  model = g_runtime.model;
  model_image = g_runtime.model_image;
  (void)xSemaphoreGive(g_runtime.lock);

  if ((model == NULL) || (model_image.dma_addr == 0ULL)) {
    return -1;
  }

  if (input_cpu != (uintptr_t)0U) {
    npu_board_dcache_flush(input_cpu, input_size);
  }

  memset(&req, 0, sizeof(req));
  memset(result, 0, sizeof(*result));

  req.ops = model->ops;
  req.op_count = model->op_count;
  req.job_id_base = job_id_base;
  req.instruction_base_cpu = (uintptr_t)model_image.cpu_addr;
  req.instruction_base_dma = model_image.dma_addr;
  req.input_cpu = input_cpu;
  req.input_dma = input_dma;
  req.input_size = input_size;
  req.wait_timeout = pdMS_TO_TICKS(5000);

  return npu_run_operator_graph(&req, result);
}

int npu_runtime_service_release_output(uint64_t dma_addr) {
  if (dma_addr == 0ULL) {
    return -1;
  }
  return npu_rtos_release_buffer(dma_addr);
}
