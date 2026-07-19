#include "main.h"
#include "lora_mwcc68d.h"
#include "lora_mwcc68d_uart.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "dht11.h"
#include "modbus_slave_regs.h"
#include "sensor.h"
#include "modbus.h"

#define CO2_READ_MS       2000
#define LIGHT_READ_MS     2000
#define SOIL_READ_MS      2000
#define DHT11_READ_MS     2000
#define MODBUS_UPLOAD_MS  2000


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

void lora_mwcc68d_test(void)
{
    static uint16_t holding_regs[REG_SENSOR_COUNT];
    static uint8_t  raw[RECV_BUFFER_SIZE];
    static uint8_t  bin[MODBUS_MAX_ADU];
    static uint8_t  resp[MODBUS_MAX_ADU];
    static uint8_t  hex[MODBUS_MAX_ADU * 2];
    static uint8_t  wrap[MODBUS_MAX_ADU * 2 + 3];
    static uint8_t  lora_pkg[RECV_BUFFER_SIZE];
	  float temperature,humidity;
    uint32_t last_co2   = 0;
    uint32_t last_light = 0;
    uint32_t last_soil  = 0;
    uint32_t last_dht11 = 0;
    uint32_t last_upload = 0;  // 上报定时器

    lora_mwcc68d_uart_init();
    holding_regs[REG_SENSOR_STATUS] = 0x0000;
    printf("\r\n=== Modbus Sensor Slave ===\r\n");
    printf("LoRa: 0x%04X -> 0x%04X  CH: 0x%02X  Modbus ID: %d\r\n",
           LORA_LOCAL_ADDR, LORA_REMOTE_ADDR, LORA_CHANNEL, MY_MODBUS_ID);
    printf("Sensors: DHT11 Light(PA4) Soil(PA6) CO2/MQ2(PA5)\r\n");

    while (1)
    {

        uint32_t now = HAL_GetTick();

        /* ── Read DHT11 every 2s ── */
        if (now - last_dht11 >= DHT11_READ_MS)
        {
            last_dht11 = now;
            if (DHT11_Read(&humidity, &temperature) == 0)
            {
                holding_regs[REG_SENSOR_TEMP] = (int16_t)(temperature * 10);
                holding_regs[REG_SENSOR_HUMI] = (int16_t)(humidity * 10);
                printf("DHT11: temp=%.1fC humi=%.1f%%\r\n", temperature, humidity);
            }
        }

        /* Read CO2 / MQ2 */
        if (now - last_co2 >= CO2_READ_MS)
        {
            last_co2 = now;
            uint16_t co2_adc = CO2_Get_ADC();
            uint8_t  co2_val = CO2_Get_Percent();
            uint8_t  co2_do  = CO2_Get_DO();
            holding_regs[REG_SENSOR_CO2] = (uint16_t)co2_val;
            holding_regs[REG_SENSOR_STATUS] = 0x0001;
            printf("CO2: ADC=%d  gas=%d%%  DO=%s\r\n",
                   co2_adc, co2_val, co2_do ? "alarm" : "normal");
        }

        /* Read Light */
        if (now - last_light >= LIGHT_READ_MS)
        {
            last_light = now;
            uint16_t light_adc = Light_Get_ADC();
            uint8_t  light_val = Light_Get_Percent();
            uint8_t  light_do  = Light_Get_DO();
            holding_regs[REG_SENSOR_LIGHT] = (uint16_t)light_val;
            printf("Light: ADC=%d  brightness=%d%%  DO=%s\r\n",
                   light_adc, light_val, light_do ? "dark" : "bright");
        }

        /* Read Soil Moisture */
        if (now - last_soil >= SOIL_READ_MS)
        {
            last_soil = now;
            uint16_t soil_adc = SoilMoisture_Get_ADC();
            uint8_t  soil_val = SoilMoisture_Get_Percent();
            uint8_t  soil_do  = SoilMoisture_Get_DO();
            holding_regs[REG_SENSOR_SOIL] = (uint16_t)soil_val;
            printf("Soil: ADC=%d  moisture=%d%%  DO=%s\r\n",
                   soil_adc, soil_val, soil_do ? "dry" : "wet");
        }

        
        if (now - last_upload >= MODBUS_UPLOAD_MS)
        {
            last_upload = now;

            // 构建标准 Modbus 0x03 响应帧
            uint8_t func = MODBUS_FC_READ_HOLDING_REGS;
            uint16_t reg_cnt = REG_SENSOR_COUNT;
            uint8_t byte_cnt = reg_cnt * 2;

            bin[0] = MY_MODBUS_ID;
            bin[1] = func;
            bin[2] = byte_cnt;

            // 填入所有传感器寄存器
            for (uint16_t i = 0; i < reg_cnt; i++)
            {
                bin[3 + i*2]   = (holding_regs[i] >> 8) & 0xFF;
                bin[3 + i*2+1] = holding_regs[i] & 0xFF;
            }

            // 添加CRC
            modbus_append_crc(bin, 3 + byte_cnt);
            uint16_t bin_len = 3 + byte_cnt + 2;

            // 转十六进制 + 包装 $...#
            uint16_t hex_len = modbus_bin_to_hex(bin, bin_len, hex);
            wrap[0] = '$';
            memcpy(wrap+1, hex, hex_len);
            wrap[1+hex_len] = '#';
            wrap[1+hex_len+1] = 0;

            // LoRa 发送
            uint16_t pkg_len = lora_mwcc68d_make_pkg(lora_pkg, RECV_BUFFER_SIZE,
                                                      LORA_CHANNEL, LORA_REMOTE_ADDR, wrap);
            lora_mwcc68d_uart_send_at_cmd(lora_pkg, pkg_len, 1000);
            printf("[Upload] %s\r\n", wrap);
        }
    }
}
	
	
	
	
	
	