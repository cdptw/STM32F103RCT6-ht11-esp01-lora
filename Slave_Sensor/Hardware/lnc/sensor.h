#ifndef __SENSOR_H__
#define __SENSOR_H__

#include "stm32f1xx_hal.h"
#include "adc.h"


/* ========== Light sensor (PA4 ADC1_CH4, PA3 DO) ========== */
uint16_t Light_Get_ADC(void);
uint8_t  Light_Get_Percent(void);
uint8_t  Light_Get_DO(void);

/* ========== Soil moisture sensor (PA6 ADC1_CH6, PA2 DO) ========== */
uint16_t SoilMoisture_Get_ADC(void);
uint8_t  SoilMoisture_Get_Percent(void);
uint8_t  SoilMoisture_Get_DO(void);

/* ========== CO2 / MQ2 sensor (PA5 ADC1_CH5, PA1 DO) ========== */
uint16_t CO2_Get_ADC(void);
uint8_t  CO2_Get_Percent(void);
uint8_t  CO2_Get_DO(void);

#endif /* __SENSORS_H__ */
