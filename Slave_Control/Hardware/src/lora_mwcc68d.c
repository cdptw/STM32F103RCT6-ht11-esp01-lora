#include "main.h"
#include "lora_mwcc68d.h"
#include "lora_mwcc68d_uart.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "modbus.h"




// 轮询从机的时间间隔（毫秒）
#define POLL_INTERVAL_MS    1500
// 通信失败重试次数
#define RETRY_COUNT         2
// 重试之间的延迟
#define RETRY_DELAY_MS      300

// 以下自动控制阈值暂时不用
#define CO2_HIGH_THRESHOLD   40
#define LIGHT_LOW_THRESHOLD  25
#define SOIL_DRY_THRESHOLD   30
#define SERVO_VENT_ANGLE     90
#define SERVO_IDLE_ANGLE     0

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

}
	
	
	
	
	