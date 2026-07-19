#ifndef __MODBUS_H__
#define __MODBUS_H__

#include <stdint.h>

/* Modbus function codes */
#define MODBUS_FC_READ_COILS          0x01   //读线圈
#define MODBUS_FC_READ_HOLDING_REGS   0x03   //读保持寄存器
#define MODBUS_FC_WRITE_SINGLE_COIL   0x05  //写单个线圈
#define MODBUS_FC_WRITE_SINGLE_REG    0x06   //写单个保持寄存器

/* Exception codes */
#define MODBUS_EXC_ILLEGAL_FUNCTION   0x01
#define MODBUS_EXC_ILLEGAL_DATA_ADDR  0x02
#define MODBUS_EXC_ILLEGAL_DATA_VALUE 0x03

/* Max ADU size */
#define MODBUS_MAX_ADU  256

/* ========== CRC16 ========== */
uint16_t modbus_crc16(uint8_t *data, uint16_t len);

/* ========== Hex codec (for LoRa transport) ========== */
uint16_t modbus_bin_to_hex(uint8_t *bin, uint16_t bin_len, uint8_t *hex_out);
int16_t  modbus_hex_to_bin(uint8_t *hex, uint16_t hex_len, uint8_t *bin_out);

/* ========== Master: build request frames ========== */
uint16_t modbus_build_read_regs(uint8_t *buf, uint8_t slave_id,
                                uint16_t start_addr, uint16_t count);
uint16_t modbus_build_write_coil(uint8_t *buf, uint8_t slave_id,
                                 uint16_t addr, uint8_t on_off);
uint16_t modbus_build_write_reg(uint8_t *buf, uint8_t slave_id,
                                uint16_t addr, uint16_t value);

/* ========== Master: validate response ========== */
int8_t modbus_validate_response(uint8_t *buf, uint16_t len,
                                uint8_t slave_id, uint8_t func_code);

/* ========== Master: parse 0x03 response ========== */
int8_t modbus_parse_read_regs(uint8_t *buf, uint16_t len,
                              uint16_t *values, uint16_t max_count);

/* ========== Slave: process request frame ========== */
uint16_t modbus_slave_process(uint8_t *rx_buf, uint16_t rx_len,
                              uint8_t *tx_buf, uint16_t tx_buf_size,
                              uint8_t my_slave_id,
                              uint16_t *holding_regs, uint16_t reg_count,
                              uint8_t *coils, uint16_t coil_count);

/* ========== Helper: append CRC to frame buffer ========== */
void modbus_append_crc(uint8_t *buf, uint16_t len);

#endif /* __MODBUS_H__ */
