#include "npu_rtos_mem.h"

#include <string.h>

/* 静态内存池中的单个块描述。 */
typedef struct {
  size_t offset;
  size_t size;
  bool used;
} npu_mem_block_t;

/* 由互斥锁保护的分配器全局上下文。 */
typedef struct {
  bool initialized;
  npu_mem_config_t cfg;
  npu_mem_block_t blocks[NPU_RTOS_MEM_MAX_BLOCKS];
  size_t block_count;
  SemaphoreHandle_t lock;
} npu_mem_ctx_t;

static npu_mem_ctx_t g_mem;

/* 将申请大小按对齐要求向上取整。 */
static size_t align_up(size_t value, size_t align) {
  return (value + align - 1U) & ~(align - 1U);
}

/* 合并相邻空闲块以降低内存碎片。 */
static void merge_free_blocks(void) {
  size_t i = 0U;
  while ((i + 1U) < g_mem.block_count) {
    npu_mem_block_t *a = &g_mem.blocks[i];
    npu_mem_block_t *b = &g_mem.blocks[i + 1U];
    if ((!a->used) && (!b->used)) {
      a->size += b->size;
      memmove(&g_mem.blocks[i + 1U], &g_mem.blocks[i + 2U],
              (g_mem.block_count - i - 2U) * sizeof(npu_mem_block_t));
      g_mem.block_count--;
      continue;
    }
    i++;
  }
}

/* 使用板级提供的内存区域初始化静态池分配器。 */
int npu_mem_init(const npu_mem_config_t *cfg) {
  if ((cfg == NULL) || (cfg->pool_cpu_base == NULL) || (cfg->pool_size == 0U)) {
    return -1;
  }

  memset(&g_mem, 0, sizeof(g_mem));
  g_mem.lock = xSemaphoreCreateMutex();
  if (g_mem.lock == NULL) {
    return -1;
  }

  g_mem.cfg = *cfg;
  g_mem.block_count = 1U;
  g_mem.blocks[0].offset = 0U;
  g_mem.blocks[0].size = cfg->pool_size;
  g_mem.blocks[0].used = false;
  g_mem.initialized = true;
  return 0;
}

/* 销毁分配器互斥锁并清空状态。 */
void npu_mem_deinit(void) {
  if (g_mem.lock != NULL) {
    vSemaphoreDelete(g_mem.lock);
    g_mem.lock = NULL;
  }
  memset(&g_mem, 0, sizeof(g_mem));
}

/* 分配一个对齐块并返回 CPU/DMA 地址。 */
int npu_mem_alloc(size_t size, npu_buffer_t *out) {
  size_t req;
  size_t i;

  if ((!g_mem.initialized) || (out == NULL) || (size == 0U)) {
    return -1;
  }

  req = align_up(size, NPU_RTOS_MEM_ALIGN_BYTES);
  if (xSemaphoreTake(g_mem.lock, portMAX_DELAY) != pdTRUE) {
    return -1;
  }

  for (i = 0U; i < g_mem.block_count; i++) {
    npu_mem_block_t *blk = &g_mem.blocks[i];
    if (blk->used || (blk->size < req)) {
      continue;
    }

    if ((blk->size > req) && (g_mem.block_count < NPU_RTOS_MEM_MAX_BLOCKS)) {
      memmove(&g_mem.blocks[i + 2U], &g_mem.blocks[i + 1U],
              (g_mem.block_count - i - 1U) * sizeof(npu_mem_block_t));
      g_mem.blocks[i + 1U].offset = blk->offset + req;
      g_mem.blocks[i + 1U].size = blk->size - req;
      g_mem.blocks[i + 1U].used = false;
      g_mem.block_count++;
      blk->size = req;
    }

    blk->used = true;
    out->cpu_addr = (void *)((uintptr_t)g_mem.cfg.pool_cpu_base + blk->offset);
    out->dma_addr = g_mem.cfg.pool_dma_base + blk->offset;
    out->size = blk->size;
    (void)xSemaphoreGive(g_mem.lock);
    return 0;
  }

  (void)xSemaphoreGive(g_mem.lock);
  return -1;
}

/* 按 DMA 基址释放块并合并空闲邻块。 */
int npu_mem_free(uint64_t dma_addr) {
  size_t i;

  if ((!g_mem.initialized) || (dma_addr < g_mem.cfg.pool_dma_base)) {
    return -1;
  }

  if (xSemaphoreTake(g_mem.lock, portMAX_DELAY) != pdTRUE) {
    return -1;
  }

  for (i = 0U; i < g_mem.block_count; i++) {
    uint64_t blk_dma = g_mem.cfg.pool_dma_base + g_mem.blocks[i].offset;
    if ((blk_dma == dma_addr) && g_mem.blocks[i].used) {
      g_mem.blocks[i].used = false;
      merge_free_blocks();
      (void)xSemaphoreGive(g_mem.lock);
      return 0;
    }
  }

  (void)xSemaphoreGive(g_mem.lock);
  return -1;
}
