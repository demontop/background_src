#ifndef NPU_RTOS_COMMON_COMPAT_H
#define NPU_RTOS_COMMON_COMPAT_H

#include <stdint.h>
#include <stddef.h>

/*
 * RTOS 版 common.h：
 * - 保留 Linux/UMD/D2D 应用层依赖的数据结构与常量
 * - 去掉 Linux 内核头依赖，便于在 RTOS_SYSTEM 内独立交付
 */

#ifndef _IOWR
#define _IOWR(type, nr, size) ((((unsigned int)(type)) << 8) | ((unsigned int)(nr)))
#endif

#ifndef dma_addr_t
typedef unsigned long long dma_addr_t;
#endif

#ifndef u64
typedef unsigned long long u64;
#endif

#ifndef PANPU_BASIC_TYPES_DEFINED
#define PANPU_BASIC_TYPES_DEFINED
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
#endif

typedef int64_t ktime_t;

#define PCIE_TYPE 0xE1

#define IOCTL_HOST_SUBMIT_DATA _IOWR(PCIE_TYPE, 3, int)
#define IOCTL_HOST_READ_RESULT _IOWR(PCIE_TYPE, 4, int)
#define IOCTL_EP_GET_JOB _IOWR(PCIE_TYPE, 5, int)
#define IOCTL_EP_PUSH_RESULT _IOWR(PCIE_TYPE, 6, int)
#define IOCTL_NPU_RUN _IOWR(PCIE_TYPE, 7, int)

struct Frame_Info {
  u32 *vframe_buf_local;
  unsigned long long pframe_buf_local;

  u32 *vframe_buf_remote;
  unsigned long long pframe_buf_remote;

  u32 *vresult_buf_local;
  unsigned long long presult_buf_local;

  ktime_t timestart;
  u64 total_latency;
};

struct Frame_Batch_Req {
  void *user_buffer;
  unsigned int buf_size;
  unsigned int read_count;
};

#define RBUF_SIZE 32U

struct PCIe_ShareMem {
  volatile uint32_t TxWrite_idx;
  volatile uint32_t TxRead_idx;
  volatile uint32_t TxStatus;
  volatile uint32_t TxReserved;

  struct Frame_Info TxRing[RBUF_SIZE];

  volatile uint32_t RxWrite_idx;
  volatile uint32_t RxRead_idx;
  volatile uint32_t RxStatus;
  volatile uint32_t RxReserved;

  struct Frame_Info RxRing[RBUF_SIZE];

  volatile uint32_t msi_addr_lo;
  volatile uint32_t msi_addr_hi;
  volatile uint32_t msi_msg;
};

struct App_Task {
  int index;
  struct Frame_Info info;
  size_t result_vaddr;
  dma_addr_t result_paddr;
  size_t result_size;
};

struct ep_pool_info {
  void *kernel_base;
  dma_addr_t phys_base;
  size_t frame_size;
};

#define COMP_FIFO_DEPTH 64U
#define KFIFO_BATCH_COUNT 10U
#define CGRA_FRAME_DESCRIPTOR_BASE 0x420000000ULL

#define FRAME_WIDTH 32U
#define FRAME_HEIGHT 32U
#define FRAME_SIZE (FRAME_WIDTH * FRAME_HEIGHT * 2U)
#define RESULT_SIZE 4096U
#define SLOT_COUNT 32U

#define SLOT_FRAME_OFFSET 0U
#define SLOT_RESULT_OFFSET 4096U
#define SLOT_SIZE 8192U
#define TOTAL_BUF_SIZE (SLOT_SIZE * SLOT_COUNT)
#define MAX_BUFF_SIZE (FRAME_SIZE * 10U)

#define REG_DOORBELL 0x00U
#define REG_FRAME_IDX 0x04U
#define REG_SRC_ADDR_L 0x08U
#define REG_SRC_ADDR_H 0x0CU
#define REG_DST_ADDR_L 0x10U
#define REG_DST_ADDR_H 0x14U

#endif /* NPU_RTOS_COMMON_COMPAT_H */
