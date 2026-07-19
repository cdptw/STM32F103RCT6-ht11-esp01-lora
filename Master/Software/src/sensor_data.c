#include "sensor_data.h"

/* Slave table ¡ª add slaves here */
slave_config_t g_slaves[] = {
    { 2, 0x0083, 0, "sensor1"  },   /* sensor slave (Slave_Lora_Sensor) */
    { 3, 0x0084, 1, "control1" },   /* actuator slave (Slave_Lora_Control) */
};
uint8_t g_slave_count = sizeof(g_slaves) / sizeof(g_slaves[0]);

slave_sensor_t g_slave_data[MAX_SLAVES];

/* Local actuators (mirror) */
uint8_t  g_led_state        = 0;
uint8_t  g_relay_state      = 0;
uint8_t  g_fill_light_state = 0;
uint16_t g_servo_angle      = 90;
uint8_t  g_pump_state       = 0;

/* Downlink command queue */
uint8_t  g_pending_cmd   = CMD_NONE;
uint16_t g_pending_value = 0;
uint8_t  g_manual_override = 0;