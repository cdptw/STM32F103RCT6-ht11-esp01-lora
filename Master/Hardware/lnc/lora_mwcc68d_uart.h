#ifndef __LORA_MWCC68D_UART_H__
#define __LORA_MWCC68D_UART_H__

#include "stm32f1xx_hal.h"

extern uint8_t recv_char_lora;

#define MSG_MAX_NUM             (25)
#define RECV_BUFFER_SIZE        (128)

extern volatile uint16_t recv_cnt;
extern volatile uint16_t recv_buffer_write_index;
extern volatile uint16_t recv_buffer_read_index;

extern uint8_t recv_buffer_loop[MSG_MAX_NUM][RECV_BUFFER_SIZE];
extern uint8_t recv_msg_read_index;
extern uint8_t recv_msg_write_index;
extern uint8_t recv_msg_write_cycle_flag;
extern volatile uint32_t lora_rx_byte_cnt;
extern volatile uint32_t lora_rx_msg_cnt;

void lora_recv_char(uint8_t chr);
void lora_mwcc68d_uart_init(void);
void lora_mwcc68d_uart_send_at_cmd(uint8_t *cmd, uint16_t len, uint16_t timeout_ms);
int8_t lora_mwcc68d_get_pkg_by_mb_id(uint8_t *buffer, uint16_t buffer_len, uint8_t mb_id);
void lora_mwcc68d_drain_all(void);
uint8_t lora_mwcc68d_msg_count(void);

#endif /* __LORA_MWCC68D_UART_H__ */



