#ifndef NPU_RTOS_RUNTIME_LIB_H
#define NPU_RTOS_RUNTIME_LIB_H

#include "cgra.h"

int ReadResult(int fd, struct npu_job_result *result);
int SubmitJob2runlist(int fd, struct npu_job_desc *job_desc, int event_num,
                      int *event_list);
struct buffer *CreateBuffer(int fd, int flag, size_t size, void *host_ptr);
int FreeBuffer(int fd, struct buffer *buf);

#endif /* NPU_RTOS_RUNTIME_LIB_H */
