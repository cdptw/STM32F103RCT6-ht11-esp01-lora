#ifndef __ESP01_H__      //if not  define  
#define __ESP01_H__ 

#include "stm32f1xx_hal.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>       
#include "sensor_data.h"  
#include <stdlib.h>

typedef enum{
	AT_ACK_OK = 0,
	AT_ACK_SEND_OK,
	AT_ACK_ERROR,
	AT_ACK_SEND_READY,  /* > */
	AT_ACK_MAX_NUM
}AT_ACK_ENUM;



int esp8266_add_byte_to_rxbuff(uint8_t dat);
void ESP01_Init(void);
void ESP01_Loop(void);




#endif




