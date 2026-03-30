#ifndef NPU_MODEL_BUNDLE_H
#define NPU_MODEL_BUNDLE_H

#include "operator_descriptor_rtos.h"

#include <stddef.h>
#include <stdint.h>

/* RTOS_SYSTEM 内置的离线模型包：算子描述 + 指令/权重镜像。 */
typedef struct {
  const char *name;
  const OperatorDescriptor *ops;
  size_t op_count;
  const uint8_t *image;
  size_t image_size;
} npu_model_bundle_t;

/* 返回当前默认交付模型。 */
const npu_model_bundle_t *npu_model_get_default_bundle(void);

#endif /* NPU_MODEL_BUNDLE_H */
