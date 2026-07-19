#ifndef __MODBUS_SLAVE_REGS_H__
#define __MODBUS_SLAVE_REGS_H__

#include "stm32f1xx_hal.h"

/* Modbus slave ID for this sensor node */
#define MY_MODBUS_ID          2

/* Register map ¡ª must match Master's modbus_master.h */
#define REG_SENSOR_TEMP       0x0000
#define REG_SENSOR_HUMI       0x0001
#define REG_SENSOR_CO2        0x0002
#define REG_SENSOR_LIGHT      0x0003
#define REG_SENSOR_SOIL       0x0004
#define REG_SENSOR_STATUS     0x0005
#define REG_SENSOR_COUNT      6

#endif /* __MODBUS_SLAVE_REGS_H__ */
