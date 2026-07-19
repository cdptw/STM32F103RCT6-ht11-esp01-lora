#ifndef __DHT11_H__
#define __DHT11_H__


#include "stm32f1xx_hal.h"
#include "delay.h"
#include <stdio.h>


//void DHT11_Read(void);
uint8_t DHT11_Read(float *p_humidity, float *p_temperature);

#endif

