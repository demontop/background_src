#include "systick_lib.h"

volatile unsigned int uwTick;
volatile unsigned int system_tick_ms = 0;
HAL_TickFreqTypeDef uwTickFreq = HAL_TICK_FREQ_DEFAULT;  /* 1KHz */

void HAL_IncTick(void)
{
  uwTick += uwTickFreq;
}

unsigned int HAL_GetTick(void)
{
  return uwTick;
}

void HAL_Delay(unsigned int Delay)
{
  unsigned int tickstart = HAL_GetTick();
  unsigned int wait = Delay;

  /* Add a freq to guarantee minimum wait */
  if (wait < HAL_MAX_DELAY)
  {
    wait += (unsigned int)(uwTickFreq);
  }

  while ((HAL_GetTick() - tickstart) < wait)
  {
  }
}


void SysTick_Handler(void)
{
  system_tick_ms++;
  HAL_IncTick();
}

unsigned int get_current_time_ms(void)
{
    return system_tick_ms;
}