#ifndef _SYSTICK_LIB_H_
#define _SYSTICK_LIB_H_

#define HAL_MAX_DELAY      0xFFFFFFFFU

typedef enum
{
  HAL_TICK_FREQ_10HZ         = 100U,
  HAL_TICK_FREQ_100HZ        = 10U,
  HAL_TICK_FREQ_1KHZ         = 1U,
  HAL_TICK_FREQ_DEFAULT      = HAL_TICK_FREQ_1KHZ
} HAL_TickFreqTypeDef;

void HAL_IncTick(void);
unsigned int HAL_GetTick(void);
void HAL_Delay(unsigned int Delay);

#endif