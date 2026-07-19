#include "delay.h"

void delay_us(uint16_t us)
{
  __HAL_TIM_SET_COUNTER(&htim5, 0);
  HAL_TIM_Base_Start(&htim5);

  while (__HAL_TIM_GET_COUNTER(&htim5) < us);

  HAL_TIM_Base_Stop(&htim5);
}

void delay_ms(uint16_t ms)
{
  while (ms > 0)
  {
    if (ms >= 65)
    {
      delay_us(65000);
      ms -= 65;
    }
    else
    {
      delay_us(ms * 1000);
      ms = 0;
    }
  }
}
