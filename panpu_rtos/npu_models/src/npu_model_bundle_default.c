#include "npu_model_bundle.h"

extern const uint8_t g_npu_model_default_image[];
extern const size_t g_npu_model_default_image_size;

/*
 * 默认模型描述取自仓库内已存在的 CGRA UMD 两算子版本：
 * - 指令偏移/大小与 NetModel/model_0229_3layer 的前两个算子一致
 * - if_output 元数据完整，可直接驱动 npu_run_operator_graph()
 */
static const OperatorDescriptor g_npu_model_default_ops[] = {
    {
        .output_size = 65536U,
        .con_address_op = UINT32_MAX,
        .op_name = "CBR_32_4",
        .op_id = 0U,
        .pre_op = {0U},
        .pre_op_len = 0,
        .next_op = {1U},
        .next_op_len = 1,
        .if_input = true,
        .if_output = false,
        .idma_pos = 0U,
        .hex_instr_size = 5760U,
        .hex_weight_size = 113664U,
        .hex_fmap_size = 65536U,
        .group = 1U,
    },
    {
        .output_size = 65536U,
        .con_address_op = UINT32_MAX,
        .op_name = "CBR_32_32",
        .op_id = 1U,
        .pre_op = {0U},
        .pre_op_len = 1,
        .next_op = {0U},
        .next_op_len = 0,
        .if_input = false,
        .if_output = true,
        .idma_pos = 1920U,
        .hex_instr_size = 5760U,
        .hex_weight_size = 113664U,
        .hex_fmap_size = 65536U,
        .group = 1U,
    },
};

static const npu_model_bundle_t g_npu_model_default_bundle = {
    .name = "cgra_umd_2op_default",
    .ops = g_npu_model_default_ops,
    .op_count = sizeof(g_npu_model_default_ops) / sizeof(g_npu_model_default_ops[0]),
    .image = g_npu_model_default_image,
    .image_size = 0U,
};

const npu_model_bundle_t *npu_model_get_default_bundle(void) {
  /*
   * g_npu_model_default_bundle.image_size 由另一个翻译单元导出。
   * 这里通过局部静态副本把它填满，避免在头文件里暴露内部符号名。
   */
  static npu_model_bundle_t bundle;
  static int initialized = 0;

  if (!initialized) {
    bundle = g_npu_model_default_bundle;
    bundle.image_size = g_npu_model_default_image_size;
    initialized = 1;
  }
  return &bundle;
}
