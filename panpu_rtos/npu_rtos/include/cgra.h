#ifndef NPU_RTOS_CGRA_COMPAT_H
#define NPU_RTOS_CGRA_COMPAT_H

#include <stddef.h>
#include <stdint.h>

/*
 * RTOS 交付目录内的 UMD 兼容头：
 * - 保留 Linux/UMD 使用的结构体布局和宏名
 * - 便于把原有 `RuntimeApi.c` / `net.c` 风格代码迁入 RTOS_SYSTEM
 */
#define NPU_IOC_MAGIC 'N'
#define NPU_IOCTL_SUBMIT_JOB 0U
#define NPU_IOCTL_WAIT_JOB 1U
#define NPU_IOCTL_CREATE_BUFFER 2U
#define NPU_IOCTL_FREE_BUFFER 3U

#define MEM_COPY_HOST_PTR 1U
#define MEM_ALLOC 0U

struct npu_job_desc {
  uint32_t job_id;
  void *instructions_va;
  void *instructions_pa;
  size_t instruction_size;
  void *input_data_va;
  void *input_data_pa;
  size_t input_size;
  void *output_buf_va;
  void *output_buf_pa;
  size_t output_size;
  size_t event_num;
  void *event;
  size_t group;
  size_t auto_free_size;
  unsigned long long auto_free_paddr;
  void *auto_free_vaddr;
};

struct npu_job_result {
  uint32_t job_id;
  int status;
  size_t output_size;
  void *host_buf;
};

struct buffer_desc {
  uint32_t size;
  void *devaddr;
  void *paddr;
  uint32_t flag;
  void *host_ptr;
};

struct buffer {
  size_t *vaddr;
  size_t *paddr;
  size_t size;
};

typedef struct {
  int fd;
} Runlist;

#endif /* NPU_RTOS_CGRA_COMPAT_H */
