#include "npu_network_runner.h"

#include <string.h>

/* 按逻辑 op_id 查找算子描述索引。 */
static int find_op_index(const OperatorDescriptor *ops, size_t count,
                         uint32_t op_id, size_t *out_idx) {
  size_t i;
  if ((ops == NULL) || (out_idx == NULL)) {
    return -1;
  }
  for (i = 0U; i < count; i++) {
    if (ops[i].op_id == op_id) {
      *out_idx = i;
      return 0;
    }
  }
  return -1;
}

/* 查找包含目标 DMA 地址的拥有者缓冲区。 */
static size_t find_owner_index(const npu_buffer_t *buffers, const bool *owners,
                               size_t count, uint64_t dma_addr) {
  size_t i;
  for (i = 0U; i < count; i++) {
    if (!owners[i]) {
      continue;
    }
    if ((dma_addr >= buffers[i].dma_addr) &&
        (dma_addr < (buffers[i].dma_addr + buffers[i].size))) {
      return i;
    }
  }
  return SIZE_MAX;
}

/* 在 task_id 列表中查找指定任务 id 的下标。 */
static size_t find_task_id_index(const uint32_t *task_ids, size_t count,
                                 uint32_t task_id) {
  size_t i;
  for (i = 0U; i < count; i++) {
    if (task_ids[i] == task_id) {
      return i;
    }
  }
  return SIZE_MAX;
}

/* 判断某个 DMA 基址是否已加入 auto_free 列表，避免重复释放。 */
static bool dma_already_listed(const uint64_t *dma_list, uint16_t count,
                               uint64_t dma_addr) {
  uint16_t i;
  for (i = 0U; i < count; i++) {
    if (dma_list[i] == dma_addr) {
      return true;
    }
  }
  return false;
}

/* 统计每个算子输出还会被多少后继节点消费。 */
static int build_consumer_counts(const OperatorDescriptor *ops, size_t count,
                                 uint16_t *consumer_counts) {
  size_t i;

  if ((ops == NULL) || (consumer_counts == NULL)) {
    return -1;
  }

  memset(consumer_counts, 0, count * sizeof(uint16_t));
  for (i = 0U; i < count; i++) {
    size_t j;
    for (j = 0U; j < (size_t)ops[i].pre_op_len; j++) {
      size_t pre_idx = SIZE_MAX;
      if (find_op_index(ops, count, ops[i].pre_op[j], &pre_idx) != 0) {
        return -1;
      }
      consumer_counts[pre_idx]++;
    }
  }

  return 0;
}

/* 提交整张算子图并返回最终输出缓冲信息。 */
int npu_run_operator_graph(const npu_infer_request_t *req,
                           npu_infer_result_t *res) {
  npu_buffer_t *outputs;
  bool *owners;
  bool *scheduled_auto_free;
  bool *output_done;
  uint32_t *output_task_ids;
  uint16_t *remaining_consumers;
  size_t output_task_count = 0U;
  size_t output_done_count = 0U;
  size_t final_owner_idx = SIZE_MAX;
  size_t i;
  bool primary_output_ready = false;
  uint32_t primary_output_task_id = 0U;
  TickType_t wait_start_tick = 0U;
  int ret = -1;

  if ((req == NULL) || (res == NULL) || (req->ops == NULL) ||
      (req->op_count == 0U)) {
    return -1;
  }

  memset(res, 0, sizeof(*res));
  /* 为每个算子分配运行期记录数组。 */
  outputs = pvPortMalloc(req->op_count * sizeof(npu_buffer_t));
  owners = pvPortMalloc(req->op_count * sizeof(bool));
  scheduled_auto_free = pvPortMalloc(req->op_count * sizeof(bool));
  output_done = pvPortMalloc(req->op_count * sizeof(bool));
  output_task_ids = pvPortMalloc(req->op_count * sizeof(uint32_t));
  remaining_consumers = pvPortMalloc(req->op_count * sizeof(uint16_t));
  if ((outputs == NULL) || (owners == NULL) || (scheduled_auto_free == NULL) ||
      (output_done == NULL) || (output_task_ids == NULL) ||
      (remaining_consumers == NULL)) {
    goto cleanup;
  }
  memset(outputs, 0, req->op_count * sizeof(npu_buffer_t));
  memset(owners, 0, req->op_count * sizeof(bool));
  memset(scheduled_auto_free, 0, req->op_count * sizeof(bool));
  memset(output_done, 0, req->op_count * sizeof(bool));
  if (build_consumer_counts(req->ops, req->op_count, remaining_consumers) != 0) {
    goto cleanup;
  }

  /* 为每个算子节点构建并提交 RTOS 任务。 */
  for (i = 0U; i < req->op_count; i++) {
    const OperatorDescriptor *op = &req->ops[i];
    npu_operator_task_t task;
    size_t j;
    uint32_t con_id = op->con_address_op;

    memset(&task, 0, sizeof(task));
    task.task_id = req->job_id_base + op->op_id;
    if (req->instruction_base_cpu != (uintptr_t)0U) {
      task.instruction_cpu = req->instruction_base_cpu + op->idma_pos;
    }
    task.instruction_dma = req->instruction_base_dma + op->idma_pos;
    task.image_dma_base = req->instruction_base_dma;
    task.instruction_size = op->hex_instr_size;
    task.group = (uint16_t)op->group;
    task.deadline_ticks = 0U;

    /* 解析输入来源：外部图输入或前驱算子输出。 */
    if (op->if_input) {
      task.input_cpu = req->input_cpu;
      task.input_dma = req->input_dma;
      task.input_size = req->input_size;
    } else if (op->pre_op_len > 0) {
      size_t pre_idx = SIZE_MAX;
      if (find_op_index(req->ops, req->op_count, op->pre_op[0], &pre_idx) != 0) {
        goto cleanup;
      }
      task.input_cpu = (uintptr_t)outputs[pre_idx].cpu_addr;
      task.input_dma = outputs[pre_idx].dma_addr;
      task.input_size = outputs[pre_idx].size;
    } else {
      goto cleanup;
    }

    /* 将前驱算子 id 转换为调度依赖任务 id。 */
    task.dependency_count = 0U;
    for (j = 0U; (j < (size_t)op->pre_op_len) &&
                 (j < NPU_RTOS_MAX_DEPENDENCIES);
         j++) {
      task.dependencies[task.dependency_count++] = req->job_id_base + op->pre_op[j];
    }

    /*
     * 迁移 Linux/UMD 的 auto_free 语义：
     * 当前算子提交时，如果它恰好是某个前驱输出的最后一个消费者，
     * 就把该上游 buffer 标记到本任务，待任务完成后由驱动自动释放。
     */
    task.auto_free_count = 0U;
    for (j = 0U; j < (size_t)op->pre_op_len; j++) {
      size_t pre_idx = SIZE_MAX;
      size_t owner_idx = SIZE_MAX;
      uint64_t owner_dma;

      if (find_op_index(req->ops, req->op_count, op->pre_op[j], &pre_idx) != 0) {
        goto cleanup;
      }
      if (remaining_consumers[pre_idx] == 0U) {
        continue;
      }

      remaining_consumers[pre_idx]--;
      if (remaining_consumers[pre_idx] != 0U) {
        continue;
      }

      if (owners[pre_idx]) {
        owner_idx = pre_idx;
      } else {
        owner_idx = find_owner_index(outputs, owners, req->op_count,
                                     outputs[pre_idx].dma_addr);
      }
      if (owner_idx == SIZE_MAX) {
        continue;
      }

      owner_dma = outputs[owner_idx].dma_addr;
      if ((owner_dma == 0ULL) ||
          dma_already_listed(task.auto_free_dma, task.auto_free_count,
                             owner_dma)) {
        continue;
      }
      if (task.auto_free_count < NPU_RTOS_MAX_AUTO_FREE) {
        task.auto_free_dma[task.auto_free_count++] = owner_dma;
        scheduled_auto_free[owner_idx] = true;
      }
    }

    /* 处理需要共享同一底层分配的拼接输出。 */
    if (con_id != UINT32_MAX) {
      size_t con_idx = SIZE_MAX;
      if (find_op_index(req->ops, req->op_count, con_id, &con_idx) != 0) {
        goto cleanup;
      }

      if (op->op_id < con_id) {
        npu_buffer_t buf;
        size_t alloc_size = op->output_size + req->ops[con_idx].output_size;
        if (npu_rtos_create_buffer(alloc_size, &buf) != 0) {
          goto cleanup;
        }
        outputs[i] = buf;
        owners[i] = true;

        outputs[con_idx].cpu_addr = (void *)((uintptr_t)buf.cpu_addr + op->output_size);
        outputs[con_idx].dma_addr = buf.dma_addr + op->output_size;
        outputs[con_idx].size = req->ops[con_idx].output_size;
        owners[con_idx] = false;
      } else if (outputs[i].dma_addr == 0ULL) {
        goto cleanup;
      }
    } else if (outputs[i].dma_addr == 0ULL) {
      if (npu_rtos_create_buffer(op->output_size, &outputs[i]) != 0) {
        goto cleanup;
      }
      owners[i] = true;
    }

    task.output_cpu = (uintptr_t)outputs[i].cpu_addr;
    task.output_dma = outputs[i].dma_addr;
    task.output_size = op->output_size;

    if (npu_rtos_submit_task(&task, portMAX_DELAY) != 0) {
      goto cleanup;
    }

    if (op->if_output) {
      output_task_ids[output_task_count++] = task.task_id;
    }
  }

  /* 等待所有输出任务完成，并按 task_id 精确匹配输出任务结果。 */
  if (output_task_count == 0U) {
    goto cleanup;
  }
  primary_output_task_id = output_task_ids[output_task_count - 1U];

  if (req->wait_timeout != portMAX_DELAY) {
    wait_start_tick = xTaskGetTickCount();
  }

  while (output_done_count < output_task_count) {
    npu_task_result_t wait_res;
    TickType_t wait_slice = req->wait_timeout;
    size_t hit_idx;

    if (req->wait_timeout != portMAX_DELAY) {
      TickType_t elapsed = xTaskGetTickCount() - wait_start_tick;
      if (elapsed >= req->wait_timeout) {
        goto cleanup;
      }
      wait_slice = req->wait_timeout - elapsed;
      if (wait_slice == 0U) {
        wait_slice = 1U;
      }
    }

    if (npu_rtos_wait_result(&wait_res, wait_slice) != 0) {
      goto cleanup;
    }

    hit_idx = find_task_id_index(output_task_ids, output_task_count,
                                 wait_res.task_id);
    if (hit_idx == SIZE_MAX) {
      continue;
    }
    if (output_done[hit_idx]) {
      continue;
    }
    output_done[hit_idx] = true;
    output_done_count++;

    if (wait_res.task_id == primary_output_task_id) {
      res->status = wait_res.status;
      res->output_task_id = wait_res.task_id;
      res->output_cpu = wait_res.output_cpu;
      res->output_dma = wait_res.output_dma;
      res->output_size = wait_res.output_size;
      primary_output_ready = true;
    }
  }

  if (!primary_output_ready) {
    goto cleanup;
  }

  /* 释放中间缓冲，保留最终输出所属缓冲。 */
  final_owner_idx =
      find_owner_index(outputs, owners, req->op_count, res->output_dma);
  for (i = 0U; i < req->op_count; i++) {
    if (!owners[i]) {
      continue;
    }
    if ((i == final_owner_idx) || scheduled_auto_free[i]) {
      continue;
    }
    (void)npu_rtos_release_buffer(outputs[i].dma_addr);
  }

  ret = 0;

cleanup:
  /* 失败时释放所有已拥有缓冲，避免内存泄漏。 */
  if (ret != 0) {
    for (i = 0U; i < req->op_count; i++) {
      if (owners != NULL && owners[i]) {
        (void)npu_rtos_release_buffer(outputs[i].dma_addr);
      }
    }
  }

  if (outputs != NULL) {
    vPortFree(outputs);
  }
  if (owners != NULL) {
    vPortFree(owners);
  }
  if (scheduled_auto_free != NULL) {
    vPortFree(scheduled_auto_free);
  }
  if (output_done != NULL) {
    vPortFree(output_done);
  }
  if (output_task_ids != NULL) {
    vPortFree(output_task_ids);
  }
  if (remaining_consumers != NULL) {
    vPortFree(remaining_consumers);
  }
  return ret;
}
