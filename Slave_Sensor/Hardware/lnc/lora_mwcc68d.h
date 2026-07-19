#ifndef __LORA_MWCC68D_H__
#define __LORA_MWCC68D_H__

#include <stdint.h>

/* 信道与地址配置（需与模块 AT+ADDR 一致） */
#define LORA_CHANNEL        0x01    /* 通信信道 */
#define LORA_LOCAL_ADDR     0x0083  /* 本机(从机)LoRa地址 */
#define LORA_REMOTE_ADDR    0x0082  /* 主机(03_usart)LoRa地址 */

void lora_mwcc68d_test(void);

uint8_t  lora_mwcc68d_make_pkg(uint8_t *buffer, uint8_t buffer_len, uint8_t channel, uint16_t addr, uint8_t *datstr);
int8_t   lora_mwcc68d_get_pkg(uint8_t *buffer, uint16_t buffer_len);

#endif /* __LORA_MWCC68D_H__ */


