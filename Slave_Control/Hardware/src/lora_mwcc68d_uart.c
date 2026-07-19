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
    /* Re-arm RX if it was stopped by TX or error */
    if (huart3.RxState != HAL_UART_STATE_READY) {
        huart3.RxState = HAL_UART_STATE_READY;
        HAL_UART_Receive_IT(&huart3, &recv_char_lora, 1);
    }
}


