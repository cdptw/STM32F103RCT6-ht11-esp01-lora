#ifndef __DELAY_H__
#define __DELAY_H__

#include "stm32f1xx_hal.h"
#include "tim.h"

void delay_us(uint16_t us);
void delay_ms(uint16_t ms);

#endif
