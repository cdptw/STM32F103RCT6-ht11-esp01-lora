#ifndef __FILL_LIGHT__
#define __FILL_LIGHT__


#include "stm32f1xx_hal.h"


void FillLight_Init(void);
void FillLight_On(void);
void FillLight_Off(void);
void FillLight_Set(uint8_t on_off);


#endif