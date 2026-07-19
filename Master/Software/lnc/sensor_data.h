#ifndef __SENSOR_DATA_H__
#define __SENSOR_DATA_H__

#include <stdint.h>

#define MAX_SLAVES  4

/* Single slave config */
typedef struct {
    uint8_t  modbus_id;
    uint16_t lora_addr;
    uint8_t  type;       /* 0=sensor, 1=actuator */
    char     name[8];
} slave_config_t;

/* Per-slave sensor values */
typedef struct {
    float    temp;
    float    humi;
    uint16_t co2;
    uint16_t light;
    uint16_t soil;
    uint16_t status;   /* 0=offline 1=online 2=fault */
} slave_sensor_t;

extern slave_config_t g_slaves[];
extern uint8_t        g_slave_count;
extern slave_sensor_t g_slave_data[];

/* Actuator states (mirror of what was sent to slaves) */
extern uint8_t  g_led_state;
extern uint8_t  g_relay_state;
extern uint8_t  g_fill_light_state;
extern uint16_t g_servo_angle;
extern uint8_t  g_pump_state;

/* Downlink command queue */
#define CMD_NONE           0
#define CMD_LED_ON         1
#define CMD_LED_OFF        2
#define CMD_FILL_LIGHT_ON  3
#define CMD_FILL_LIGHT_OFF 4
#define CMD_PUMP           5
#define CMD_SERVO          6

extern uint8_t  g_pending_cmd;
extern uint16_t g_pending_value; /* for register write (pump/servo) */
extern uint8_t  g_manual_override;
	
#endif /* __SENSOR_DATA_H__ */
