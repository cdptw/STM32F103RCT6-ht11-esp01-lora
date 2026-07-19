#include "lora_mwcc68d_uart.h"
#include <stdio.h>
#include "usart.h"
#include <string.h>

uint8_t recv_char_lora = 0;

volatile uint16_t recv_cnt = 0;
volatile uint16_t recv_buffer_write_index = 0;
volatile uint16_t recv_buffer_read_index = 0;

uint8_t recv_buffer_loop[MSG_MAX_NUM][RECV_BUFFER_SIZE] = {0x00};
uint8_t recv_msg_read_index = 0;
uint8_t recv_msg_write_index = 0;
uint8_t recv_msg_write_cycle_flag = 0;

volatile uint32_t lora_rx_byte_cnt = 0;
volatile uint32_t lora_rx_msg_cnt  = 0;

void lora_recv_char(uint8_t chr)
{
    lora_rx_byte_cnt++;

    recv_buffer_loop[recv_msg_write_index][recv_buffer_write_index] = chr;
    recv_buffer_write_index++;
    if((recv_buffer_write_index >= RECV_BUFFER_SIZE))
    {
        recv_buffer_write_index = 0;
    }

    if(chr == '#')
    {
        lora_rx_msg_cnt++;
        recv_buffer_write_index = 0;
        recv_msg_write_index++;
        if(recv_msg_write_index >= MSG_MAX_NUM)
        {
            recv_msg_write_index = 0;
        }

        memset(&recv_buffer_loop[recv_msg_write_index][0], 0, RECV_BUFFER_SIZE);
    }
}

void lora_mwcc68d_uart_init(void)
{
    HAL_UART_Receive_IT(&huart3, &recv_char_lora, 1);
}

void lora_mwcc68d_uart_send_at_cmd(uint8_t *cmd, uint16_t len, uint16_t timeout_ms)
{
    HAL_UART_Transmit(&huart3, cmd, len, timeout_ms);
    huart3.RxState = HAL_UART_STATE_READY;
    HAL_UART_Receive_IT(&huart3, &recv_char_lora, 1);
}

uint8_t lora_mwcc68d_msg_count(void)
{
    if (recv_msg_write_index >= recv_msg_read_index)
        return recv_msg_write_index - recv_msg_read_index;
    else
        return MSG_MAX_NUM - recv_msg_read_index + recv_msg_write_index;
}

void lora_mwcc68d_drain_all(void)
{
    recv_msg_read_index = recv_msg_write_index;
}

/* Extract Modbus slave ID from a hex frame: "$XX..." ¡ú parse XX.
   Uses memchr (not strchr) because LoRa packet header may contain 0x00 bytes. */
static uint8_t extract_mb_id(uint8_t *buf)
{
    char *s = (char *)memchr(buf, '$', RECV_BUFFER_SIZE);
    if (!s || !s[1] || !s[2]) return 0xFF;  /* invalid */

    uint8_t hi = s[1], lo = s[2], id = 0;
    if (hi >= '0' && hi <= '9')      id = (hi - '0') << 4;
    else if (hi >= 'A' && hi <= 'F') id = (hi - 'A' + 10) << 4;
    else if (hi >= 'a' && hi <= 'f') id = (hi - 'a' + 10) << 4;
    else return 0xFF;

    if (lo >= '0' && lo <= '9')      id |= (lo - '0');
    else if (lo >= 'A' && lo <= 'F') id |= (lo - 'A' + 10);
    else if (lo >= 'a' && lo <= 'f') id |= (lo - 'a' + 10);
    else return 0xFF;

    return id;
}

int8_t lora_mwcc68d_get_pkg_by_mb_id(uint8_t *buffer, uint16_t buffer_len, uint8_t mb_id)
{
    if (buffer_len < RECV_BUFFER_SIZE) return -1;

    uint8_t scanned = 0;
    while (recv_msg_write_index != recv_msg_read_index)
    {
        scanned++;
        memcpy(buffer, &recv_buffer_loop[recv_msg_read_index][0], RECV_BUFFER_SIZE);
        recv_msg_read_index++;
        if (recv_msg_read_index >= MSG_MAX_NUM)
            recv_msg_read_index = 0;

        uint8_t id = extract_mb_id(buffer);
        printf("[LoRa] scan msg#%d id=%02X expect=%02X: ", scanned, id, mb_id);
        /* print printable chars until # or 40 chars */
        for (int i = 0; i < 40 && ((char *)buffer)[i]; i++) {
            uint8_t c = ((char *)buffer)[i];
            if (c >= 0x20 && c <= 0x7E) putchar(c);
            else if (c == '\r' || c == '\n') break;
            else printf("[%02X]", c);
        }
        printf("\r\n");

        if (id == mb_id)
            return 0;   /* matching message found */
        /* non-matching: discarded, continue scanning */
    }
    if (scanned == 0) printf("[LoRa] scan: buffer empty, expect=%02X\r\n", mb_id);
    return -1;  /* no matching message */
}
