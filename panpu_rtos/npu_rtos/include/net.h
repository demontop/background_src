#ifndef NPU_RTOS_NET_COMPAT_H
#define NPU_RTOS_NET_COMPAT_H

#include "common.h"

typedef struct {
  unsigned long long paddr;
  size_t vaddr;
  size_t size;
} Net_Result;

Net_Result Net1(int fd, int id_base, struct Frame_Info *frame);
dma_addr_t Net1_D2D(int fd, int id_base, struct Frame_Info *frame);

#endif /* NPU_RTOS_NET_COMPAT_H */
