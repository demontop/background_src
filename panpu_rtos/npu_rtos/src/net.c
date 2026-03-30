#include "net.h"

#include "npu_runtime_service.h"

#include <string.h>

Net_Result Net1(int fd, int id_base, struct Frame_Info *frame) {
  npu_infer_result_t infer;
  Net_Result result;
  uintptr_t input_cpu = (uintptr_t)0U;
  uint64_t input_dma = 0ULL;
  (void)fd;

  memset(&result, 0, sizeof(result));
  memset(&infer, 0, sizeof(infer));
  if (frame == NULL) {
    return result;
  }

  if (frame->pframe_buf_remote != 0ULL) {
    input_dma = frame->pframe_buf_remote;
    input_cpu = (uintptr_t)frame->vframe_buf_remote;
  } else {
    input_dma = frame->pframe_buf_local;
    input_cpu = (uintptr_t)frame->vframe_buf_local;
  }

  if (npu_runtime_service_run((uint32_t)id_base, input_cpu, input_dma,
                              (size_t)FRAME_SIZE, &infer) != 0) {
    return result;
  }

  result.paddr = infer.output_dma;
  result.vaddr = (size_t)infer.output_cpu;
  result.size = infer.output_size;
  return result;
}

dma_addr_t Net1_D2D(int fd, int id_base, struct Frame_Info *frame) {
  Net_Result result = Net1(fd, id_base, frame);
  return (dma_addr_t)result.paddr;
}
