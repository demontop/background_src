#ifndef OPERATOR_DESCRIPTOR_RTOS_H
#define OPERATOR_DESCRIPTOR_RTOS_H

#include <stdbool.h>
#include <stdint.h>

#define OP_MAX_PRE_OP 8
#define OP_MAX_NEXT_OP 8
#define OP_MAX_NAME_LEN 64

/* RTOS 图执行器使用的离线编译算子元数据。 */
typedef struct {
  uint32_t output_size;
  uint32_t con_address_op;
  char op_name[OP_MAX_NAME_LEN];
  uint32_t op_id;
  uint32_t pre_op[OP_MAX_PRE_OP];
  int pre_op_len;
  uint32_t next_op[OP_MAX_NEXT_OP];
  int next_op_len;
  bool if_input;
  bool if_output;
  uint32_t idma_pos;
  uint32_t hex_instr_size;
  uint32_t hex_weight_size;
  uint32_t hex_fmap_size;
  uint32_t group;
} OperatorDescriptor;

#endif /* OPERATOR_DESCRIPTOR_RTOS_H */
