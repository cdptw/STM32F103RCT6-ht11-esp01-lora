#include "delay.h"


void delay_us(uint32_t us) // 100us
{
	
	__HAL_TIM_SET_COUNTER(&htim5,0);
	HAL_TIM_Base_Start(&htim5);
	
	while(__HAL_TIM_GET_COUNTER(&htim5) < us);
	HAL_TIM_Base_Stop(&htim5);
	
}


void delay_ms(uint32_t ms)
{
	if(ms >= 65)
	{
		delay_us(65535);
		ms -= 65;
	}
	else
	{
		delay_us(ms * 1000);
	}
	
	
}



