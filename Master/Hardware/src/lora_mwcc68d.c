#include "main.h"
#include "lora_mwcc68d.h"
#include "lora_mwcc68d_uart.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "esp01.h"
#include "modbus.h"
#include "sensor_data.h"
#include "modbus_master.h"

#define POLL_INTERVAL_MS    1500
#define RETRY_COUNT         2
#define RETRY_DELAY_MS      300

/* Auto-control thresholds */
#define CO2_HIGH_THRESHOLD   10
#define TEMP_LOW_THRESHOLD   15.0f  /* ℃, low temp -> servo open */
#define TEMP_HIGH_THRESHOLD  35.0f  /* ℃, high temp -> servo open */
#define LIGHT_LOW_THRESHOLD  10
#define SOIL_DRY_THRESHOLD   10
#define SERVO_VENT_ANGLE     90
#define SERVO_IDLE_ANGLE     0

/* Auto-control state tracking (module-level, synced with manual commands) */
static uint8_t  auto_fill_light = 0;
static uint16_t auto_servo      = 0;
static uint8_t  auto_pump       = 0;



uint8_t lora_mwcc68d_make_pkg(uint8_t *buffer, uint8_t buffer_len,
                               uint8_t channel, uint16_t addr, uint8_t *datstr)
{
    if (buffer_len < 4) return 0;

    buffer[0] = (addr >> 8) & 0xff;
    buffer[1] = addr & 0xff;
    buffer[2] = channel;

    uint8_t data_len = strlen((char *)datstr);
    uint8_t max_data_len = buffer_len - 3;
    if (data_len > max_data_len) data_len = max_data_len;

    memcpy(buffer + 3, datstr, data_len);

    return data_len + 3;
}

int8_t lora_mwcc68d_get_pkg(uint8_t *buffer, uint16_t buffer_len)
{
    if (buffer_len < RECV_BUFFER_SIZE) return -1;

    if (recv_msg_write_index != recv_msg_read_index)
    {
        memcpy(buffer, &recv_buffer_loop[recv_msg_read_index][0], RECV_BUFFER_SIZE);
        recv_msg_read_index++;
        if (recv_msg_read_index >= MSG_MAX_NUM)
            recv_msg_read_index = 0;
        return 0;
    }
    return -1;
}



/* Find actuator slave index, -1 if not found */
static int8_t find_actuator(void)
{
    for (uint8_t i = 0; i < g_slave_count; i++) 
	  {
        if (g_slaves[i].type == 1) return (int8_t)i;
    }
    return -1;
}

/* Build Modbus frame and send over LoRa to actuator slave */
static int8_t send_actuator_cmd(uint8_t *pkt, uint8_t *hex,
                                 uint8_t *wrap, uint8_t *lora_pkg,
                                 uint8_t *raw, uint8_t cmd_type, uint16_t value)
{
    int8_t act_idx = find_actuator();
    if (act_idx < 0) return -1;

    slave_config_t *act = &g_slaves[act_idx];
    uint16_t cmd_len = 0;

    switch (cmd_type) {
    case CMD_LED_ON:
    case CMD_LED_OFF:
        cmd_len = modbus_build_write_coil(pkt, act->modbus_id,
            COIL_ACTUATOR_LED, (cmd_type == CMD_LED_ON) ? 1 : 0);
        g_led_state = (cmd_type == CMD_LED_ON) ? 1 : 0;
        break;
    case CMD_FILL_LIGHT_ON:
    case CMD_FILL_LIGHT_OFF:
        cmd_len = modbus_build_write_coil(pkt, act->modbus_id,
            COIL_ACTUATOR_FILL_LIGHT, (cmd_type == CMD_FILL_LIGHT_ON) ? 1 : 0);
        g_fill_light_state = (cmd_type == CMD_FILL_LIGHT_ON) ? 1 : 0;
        break;
    case CMD_PUMP:
        cmd_len = modbus_build_write_coil(pkt, act->modbus_id,
            COIL_ACTUATOR_PUMP, value ? 1 : 0);
        g_pump_state = value ? 1 : 0;
        break;
    case CMD_SERVO:
        cmd_len = modbus_build_write_reg(pkt, act->modbus_id,
            REG_ACTUATOR_SERVO, value);
        g_servo_angle = value;  
        break;
    default:
        return -1;
    }

    if (cmd_len == 0) return -1;

    uint16_t hex_len = modbus_bin_to_hex(pkt, cmd_len, hex);
    wrap[0] = '$';
    memcpy(wrap + 1, hex, hex_len);
    wrap[1 + hex_len] = '#';
    wrap[1 + hex_len + 1] = '\0';

    uint16_t pkg_len = lora_mwcc68d_make_pkg(lora_pkg, RECV_BUFFER_SIZE,
                                               LORA_CHANNEL, act->lora_addr, wrap);
    printf("[Cmd] TX to %s(0x%04X): %s\r\n", act->name, act->lora_addr, wrap);
    lora_mwcc68d_uart_send_at_cmd(lora_pkg, pkg_len, 1000);

    /* Wait for actuator ACK with retries, filter by Modbus slave ID */
    uint8_t ack_retry = 5;
    while (ack_retry--)
    {
        HAL_Delay(200);
        memset(raw, 0, RECV_BUFFER_SIZE);
        if (lora_mwcc68d_get_pkg_by_mb_id(raw, RECV_BUFFER_SIZE, act->modbus_id) == 0)
        {
            printf("[Cmd] ACK: %s\r\n", (char *)raw);
            return 0;
        }
    }
    printf("[Cmd] ACK timeout for %s\r\n", act->name);
    return -1;
}

void lora_mwcc68d_test(void)
{
    static uint8_t  raw[RECV_BUFFER_SIZE];
    static uint8_t  bin[MODBUS_MAX_ADU];
    static uint8_t  lora_pkg[RECV_BUFFER_SIZE];
    static uint8_t  pkt[MODBUS_MAX_ADU];
    static uint8_t  hex[MODBUS_MAX_ADU * 2];
    static uint8_t  wrap[MODBUS_MAX_ADU * 2 + 3];
    uint16_t values[8];
    uint8_t  cur = 0;
    uint32_t last_poll = 0;

    /* Init buffers �� static to avoid stack overflow (STM32F103 default stack = 1KB) */
    static uint8_t init_pkt[MODBUS_MAX_ADU];
    static uint8_t init_hex[MODBUS_MAX_ADU * 2];
    static uint8_t init_wrap[MODBUS_MAX_ADU * 2 + 3];
    static uint8_t init_lora[RECV_BUFFER_SIZE];
    static uint8_t init_raw[RECV_BUFFER_SIZE];

    lora_mwcc68d_uart_init();

    printf("\r\n=== Modbus Master Gateway ===\r\n");
    printf("LoRa: 0x%04X  CH: 0x%02X\r\n", LORA_LOCAL_ADDR, LORA_CHANNEL);
    printf("Polling %d slave(s) every %d ms\r\n", g_slave_count, POLL_INTERVAL_MS);

    /* Init actuators to safe state */
    send_actuator_cmd(init_pkt, init_hex, init_wrap, init_lora, init_raw,
                      CMD_SERVO, 0);
    HAL_Delay(200);
    send_actuator_cmd(init_pkt, init_hex, init_wrap, init_lora, init_raw,
                      CMD_FILL_LIGHT_OFF, 0);
    HAL_Delay(200);
    send_actuator_cmd(init_pkt, init_hex, init_wrap, init_lora, init_raw,
                      CMD_PUMP, 0);
    HAL_Delay(200);

    auto_servo      = 0;
    auto_fill_light = 0;
    auto_pump       = 0;
    printf("[Init] Actuators synced: servo=0 fill=OFF pump=OFF\r\n");

    while (1)
    {
        ESP01_Loop();
        uint32_t now = HAL_GetTick();

        /* Dispatch pending command (from MQTT downlink / external trigger) */
        if (g_pending_cmd != CMD_NONE) 
				{
            printf("[Dispatch] pending cmd=%d val=%d\r\n", g_pending_cmd, g_pending_value);
            send_actuator_cmd(pkt, hex, wrap, lora_pkg, raw,
                              g_pending_cmd, g_pending_value);

            /* Manual command => disable auto-control, sync tracking vars.
               Only override if auto_mode wasn't explicitly enabled in the
               same MQTT message (esp01.c clears g_pending_cmd for auto_mode:true,
               so we only reach here for genuine manual commands). */
            g_manual_override = 1;
            auto_fill_light = g_fill_light_state;
            auto_servo      = g_servo_angle;
            auto_pump       = g_pump_state;
            printf("[Auto] Manual override ON (auto disabled)\r\n");

            g_pending_cmd   = CMD_NONE;
            g_pending_value = 0;
        }

        if (now - last_poll < POLL_INTERVAL_MS) continue;
        last_poll = now;

        /* Diagnostic: print LoRa RX stats periodically */
        {
            static uint32_t last_rx_print = 0;
            static uint32_t last_rx_bytes  = 0;
            static uint32_t last_rx_msgs   = 0;
            extern volatile uint32_t lora_rx_byte_cnt;
            extern volatile uint32_t lora_rx_msg_cnt;
            if (now - last_rx_print >= 5000) {
                uint32_t new_bytes = lora_rx_byte_cnt - last_rx_bytes;
                uint32_t new_msgs  = lora_rx_msg_cnt  - last_rx_msgs;
                printf("[LoRa] RX stats: +%lu bytes +%lu msgs (total: %lu/%lu)\r\n",
                       new_bytes, new_msgs, lora_rx_byte_cnt, lora_rx_msg_cnt);
                last_rx_bytes  = lora_rx_byte_cnt;
                last_rx_msgs   = lora_rx_msg_cnt;
                last_rx_print  = now;
            }
        }

        slave_config_t *slave = &g_slaves[cur];

        /* Skip actuators �� only poll sensor-type slaves */
        if (slave->type != 0) 
				{
            cur++;
            if (cur >= g_slave_count) cur = 0;
            continue;
        }

        /* Build Modbus Read Holding Regs (6 regs: temp, humi, co2, light, soil, status) */
        uint16_t modbus_len = modbus_build_read_regs(pkt, slave->modbus_id,
                                                       REG_SENSOR_TEMP, 6);
        uint16_t hex_len = modbus_bin_to_hex(pkt, modbus_len, hex);
        wrap[0] = '$';
        memcpy(wrap + 1, hex, hex_len);
        wrap[1 + hex_len] = '#';
        wrap[1 + hex_len + 1] = '\0';

        uint16_t pkg_len = lora_mwcc68d_make_pkg(lora_pkg, RECV_BUFFER_SIZE,
                                                   LORA_CHANNEL, slave->lora_addr, wrap);
        printf("[Modbus] TX to %s(0x%04X): %s\r\n", slave->name, slave->lora_addr, wrap);
        lora_mwcc68d_uart_send_at_cmd(lora_pkg, pkg_len, 1000);

        /* Wait for response with retries, filter by this slave's Modbus ID */
        int retry = RETRY_COUNT;
        while (retry--)
        {
            HAL_Delay(RETRY_DELAY_MS);

            memset(raw, 0, RECV_BUFFER_SIZE);
            if (lora_mwcc68d_get_pkg_by_mb_id(raw, RECV_BUFFER_SIZE, slave->modbus_id) == 0)
            {
                char *data = (char *)raw;
                printf("[Modbus] RX from %s: ", slave->name);
                /* Print skipping leading 0x00 bytes from LoRa header */
                { char *p = data; while (*p == 0 && (p - data) < RECV_BUFFER_SIZE) p++;
                  printf("%s\r\n", p); }

                char *s = (char *)memchr(data, '$', RECV_BUFFER_SIZE);
                char *e = (char *)memchr(data, '#', RECV_BUFFER_SIZE);
                if (s && e && e > s + 1)
                {
                    int16_t bin_len = modbus_hex_to_bin((uint8_t *)(s + 1),
                                                         (uint16_t)(e - s - 1), bin);
                    if (bin_len > 0 &&
                        modbus_validate_response(bin, (uint16_t)bin_len,
                                                  slave->modbus_id,
                                                  MODBUS_FC_READ_HOLDING_REGS) == 0)
                    {
                        int8_t n = modbus_parse_read_regs(bin, (uint16_t)bin_len,
                                                           values, 8);
                        if (n >= 6) {
                            g_slave_data[cur].temp   = (float)((int16_t)values[0]) / 10.0f;
                            g_slave_data[cur].humi   = (float)((int16_t)values[1]) / 10.0f;
                            g_slave_data[cur].co2    = values[2];
                            g_slave_data[cur].light  = values[3];
                            g_slave_data[cur].soil   = values[4];
                            g_slave_data[cur].status = values[5];
                            printf("[Modbus] %s: temp=%.1fC humi=%.1f%% co2=%d%% light=%d%% soil=%d%%\r\n",
                                   slave->name,
                                   g_slave_data[cur].temp,
                                   g_slave_data[cur].humi,
                                   g_slave_data[cur].co2,
                                   g_slave_data[cur].light,
                                   g_slave_data[cur].soil);

                            /* Auto-control (only when manual override not active) */
                            if (!g_manual_override) 
														{
                                						uint16_t need_servo = SERVO_IDLE_ANGLE;
							/* CO2 too high -> open vent */
							if (g_slave_data[cur].co2 >= CO2_HIGH_THRESHOLD)
								need_servo = SERVO_VENT_ANGLE;
							/* Temperature too low -> open servo (e.g. heating valve) */
							if (g_slave_data[cur].temp < TEMP_LOW_THRESHOLD)
								need_servo = SERVO_VENT_ANGLE;
							/* Temperature too high -> open servo (cooling vent) */
							if (g_slave_data[cur].temp > TEMP_HIGH_THRESHOLD)
								need_servo = SERVO_VENT_ANGLE;

                                if (need_servo != auto_servo)
													{
                                    auto_servo = need_servo;
                                    printf("[Auto] CO2=%.1f%% temp=%.1fC -> servo %d deg\r\n",
                                           (float)g_slave_data[cur].co2,
                                           g_slave_data[cur].temp,
                                           need_servo);
                                    send_actuator_cmd(pkt, hex, wrap, lora_pkg, raw,
                                                      CMD_SERVO, need_servo);
                                }
uint8_t need_fill = (g_slave_data[cur].light < LIGHT_LOW_THRESHOLD) ? 1 : 0;
                                if (need_fill != auto_fill_light) 
																{
                                    auto_fill_light = need_fill;
                                    printf("[Auto] Light %d%% -> fill light %s\r\n",
                                           g_slave_data[cur].light, need_fill ? "ON" : "OFF");
                                    send_actuator_cmd(pkt, hex, wrap, lora_pkg, raw,
                                                      need_fill ? CMD_FILL_LIGHT_ON : CMD_FILL_LIGHT_OFF, 0);
                                }

                                uint8_t need_pump = (g_slave_data[cur].soil < SOIL_DRY_THRESHOLD) ? 1 : 0;
                                if (need_pump != auto_pump) 
																{
                                    auto_pump = need_pump;
                                    printf("[Auto] Soil %d%% -> pump %s\r\n",
                                           g_slave_data[cur].soil, need_pump ? "ON" : "OFF");
                                    send_actuator_cmd(pkt, hex, wrap, lora_pkg, raw,
                                                      CMD_PUMP, need_pump);
                                }
                            }
                        }
                        break;  /* success �� don't retry */
                    }
                }
            }
        }

        if (retry < 0) 
				{
            g_slave_data[cur].status = 0x0000;
            printf("[Modbus] %s timeout\r\n", slave->name);
        }

        /* Round-robin: next slave */
        cur++;
        if (cur >= g_slave_count) cur = 0;
    }
}
