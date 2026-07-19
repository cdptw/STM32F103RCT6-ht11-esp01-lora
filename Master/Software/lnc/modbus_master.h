#ifndef __MODBUS_MASTER_H__
#define __MODBUS_MASTER_H__

#include "stm32f1xx_hal.h"

/* Modbus slave address mapping */
#define SLAVE_SENSOR_MODBUS_ID    2
#define SLAVE_SENSOR_LORA_ADDR    0x0083
#define SLAVE_ACTUATOR_MODBUS_ID  3
#define SLAVE_ACTUATOR_LORA_ADDR  0x0084

/* Register definitions for sensor slave */
#define REG_SENSOR_TEMP       0x0000
#define REG_SENSOR_HUMI       0x0001
#define REG_SENSOR_CO2        0x0002
#define REG_SENSOR_LIGHT      0x0003
#define REG_SENSOR_SOIL       0x0004
#define REG_SENSOR_STATUS     0x0005
#define REG_SENSOR_COUNT      6

/* Coil definitions for actuator slave */
#define COIL_ACTUATOR_LED        0x0000
#define COIL_ACTUATOR_RELAY      0x0001
#define COIL_ACTUATOR_FILL_LIGHT 0x0002
#define COIL_ACTUATOR_PUMP       0x0003
#define COIL_ACTUATOR_COUNT      4

/* Register definitions for actuator slave */
#define REG_ACTUATOR_SERVO    0x0000
#define REG_ACTUATOR_LED_RD   0x0001
#define REG_ACTUATOR_RELAY_RD 0x0002
#define REG_ACTUATOR_COUNT    3

void modbus_master_init(void);
void modbus_master_poll(void);

/* Send command from external trigger (e.g. MQTT downlink) */
void modbus_master_send_coil_cmd(uint8_t modbus_id, uint16_t lora_addr,
                                 uint16_t coil_addr, uint8_t on_off);
void modbus_master_send_reg_cmd(uint8_t modbus_id, uint16_t lora_addr,
                                uint16_t reg_addr, uint16_t value);

#endif /* __MODBUS_MASTER_H__ */
