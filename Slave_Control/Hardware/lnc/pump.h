#ifndef __PUMP_H__
#define __PUMP_H__

#include <stdint.h>

void Pump_Init(void);
void Pump_On(void);
void Pump_Off(void);
void Pump_Set(uint8_t on_off);

#endif /* __PUMP_H__ */
