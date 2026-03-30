#ifndef NPU_RTOS_INTEGRATION_H
#define NPU_RTOS_INTEGRATION_H

#include <stdint.h>

/*
 * Set to 1 to enable the localized NPU RTOS startup bridge.
 * Set to 0 if you only want the FreeRTOS + lwIP path.
 */
#ifndef ENABLE_NPU_RTOS_INTEGRATION
#define ENABLE_NPU_RTOS_INTEGRATION 0
#endif

void npu_rtos_integration_start(void);
void app_custom_start(void);
void npu_rtos_irq_core_done_from_isr(uint32_t core_id);

#endif /* NPU_RTOS_INTEGRATION_H */
