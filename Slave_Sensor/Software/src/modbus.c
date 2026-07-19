#include "modbus.h"
#include <string.h>

/* ========== CRC16 (Modbus polynomial 0xA001) ========== */
uint16_t modbus_crc16(uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;  //固定为0xFFFF 校验位
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return (crc << 8) | (crc >> 8);
}

void modbus_append_crc(uint8_t *buf, uint16_t len)
{
    uint16_t crc = modbus_crc16(buf, len);
    buf[len]     = crc & 0xFF;
    buf[len + 1] = crc >> 8;
}

/* ========== Hex codec ========== */
uint16_t modbus_bin_to_hex(uint8_t *bin, uint16_t bin_len, uint8_t *hex_out)
{
    static const char hex_chars[] = "0123456789ABCDEF";
    for (uint16_t i = 0; i < bin_len; i++) {
        hex_out[i * 2]     = hex_chars[bin[i] >> 4];
        hex_out[i * 2 + 1] = hex_chars[bin[i] & 0x0F];
    }
    return bin_len * 2;
}

int16_t modbus_hex_to_bin(uint8_t *hex, uint16_t hex_len, uint8_t *bin_out)
{
    if (hex_len & 1) return -1;
    uint16_t bin_len = hex_len / 2;
    for (uint16_t i = 0; i < bin_len; i++) {
        uint8_t hi = hex[i * 2];
        uint8_t lo = hex[i * 2 + 1];
        if (hi >= '0' && hi <= '9') hi -= '0';
        else if (hi >= 'A' && hi <= 'F') hi = hi - 'A' + 10;
        else if (hi >= 'a' && hi <= 'f') hi = hi - 'a' + 10;
        else return -1;
        if (lo >= '0' && lo <= '9') lo -= '0';
        else if (lo >= 'A' && lo <= 'F') lo = lo - 'A' + 10;
        else if (lo >= 'a' && lo <= 'f') lo = lo - 'a' + 10;
        else return -1;
        bin_out[i] = (hi << 4) | lo;
    }
    return (int16_t)bin_len;
}

/* ========== Master: build request frames ========== */

uint16_t modbus_build_read_regs(uint8_t *buf, uint8_t slave_id,
                                uint16_t start_addr, uint16_t count)
{
    buf[0] = slave_id;
    buf[1] = MODBUS_FC_READ_HOLDING_REGS;
    buf[2] = (start_addr >> 8) & 0xFF;
    buf[3] = start_addr & 0xFF;
    buf[4] = (count >> 8) & 0xFF;
    buf[5] = count & 0xFF;
    modbus_append_crc(buf, 6);
    return 8;
}

uint16_t modbus_build_write_coil(uint8_t *buf, uint8_t slave_id,
                                 uint16_t addr, uint8_t on_off)
{
    buf[0] = slave_id;
    buf[1] = MODBUS_FC_WRITE_SINGLE_COIL;
    buf[2] = (addr >> 8) & 0xFF;
    buf[3] = addr & 0xFF;
    buf[4] = on_off ? 0xFF : 0x00;
    buf[5] = 0x00;
    modbus_append_crc(buf, 6);
    return 8;
}

uint16_t modbus_build_write_reg(uint8_t *buf, uint8_t slave_id,
                                uint16_t addr, uint16_t value)
{
    buf[0] = slave_id;
    buf[1] = MODBUS_FC_WRITE_SINGLE_REG;
    buf[2] = (addr >> 8) & 0xFF;
    buf[3] = addr & 0xFF;
    buf[4] = (value >> 8) & 0xFF;
    buf[5] = value & 0xFF;
    modbus_append_crc(buf, 6);
    return 8;
}

/* ========== Master: validate response ========== */

int8_t modbus_validate_response(uint8_t *buf, uint16_t len,
                                uint8_t slave_id, uint8_t func_code)
{
    if (len < 4) return -1;

    uint16_t rx_crc = buf[len - 1] << 8 | buf[len - 2];
    uint16_t calc_crc = modbus_crc16(buf, len - 2);
    if (rx_crc != calc_crc) return -1;

    if (buf[1] & 0x80) return -2;

    if (buf[0] != slave_id || buf[1] != func_code) return -3;

    return 0;
}

/* ========== Master: parse 0x03 response ========== */

int8_t modbus_parse_read_regs(uint8_t *buf, uint16_t len,
                              uint16_t *values, uint16_t max_count)
{
    if (len < 5) return -1;

    uint8_t byte_count = buf[2];
    uint16_t reg_count = byte_count / 2;

    if (reg_count > max_count) reg_count = max_count;
    if (len < (uint16_t)(3 + byte_count + 2)) return -1;

    for (uint16_t i = 0; i < reg_count; i++) {
        values[i] = ((uint16_t)buf[3 + i * 2] << 8) | buf[4 + i * 2];
    }
    return (int8_t)reg_count;
}

/* ========== Slave: process request ========== */

uint16_t modbus_slave_process(uint8_t *rx_buf, uint16_t rx_len,
                              uint8_t *tx_buf, uint16_t tx_buf_size,
                              uint8_t my_slave_id,
                              uint16_t *holding_regs, uint16_t reg_count,
                              uint8_t *coils, uint16_t coil_count)
{
    if (rx_len < 4) return 0;

    uint16_t rx_crc = rx_buf[rx_len - 1] << 8 | rx_buf[rx_len - 2];
    if (modbus_crc16(rx_buf, rx_len - 2) != rx_crc) return 0;

    if (rx_buf[0] != my_slave_id) return 0;

    uint8_t func = rx_buf[1];
    uint16_t addr;
    uint16_t count;
    uint16_t resp_len;

    switch (func)
    {

    case MODBUS_FC_READ_HOLDING_REGS:
        if (rx_len < 8) goto exception;
        addr  = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
        count = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];
        if (count == 0 || count > 125) goto exception;
        if (addr + count > reg_count) goto exception;

        tx_buf[0] = my_slave_id;
        tx_buf[1] = func;
        tx_buf[2] = (uint8_t)(count * 2);
        for (uint16_t i = 0; i < count; i++)
        {
            tx_buf[3 + i * 2]     = (holding_regs[addr + i] >> 8) & 0xFF;
            tx_buf[3 + i * 2 + 1] = holding_regs[addr + i] & 0xFF;
        }
        resp_len = 3 + count * 2;
        modbus_append_crc(tx_buf, resp_len);
        return resp_len + 2;

    case MODBUS_FC_WRITE_SINGLE_REG:
        if (rx_len < 8) goto exception;
        addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
        if (addr >= reg_count) goto exception;
        holding_regs[addr] = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];
        memcpy(tx_buf, rx_buf, rx_len);
        return rx_len;

    case MODBUS_FC_WRITE_SINGLE_COIL:
        if (rx_len < 8) goto exception;
        addr = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
        if (addr >= coil_count) goto exception;
        coils[addr] = (rx_buf[4] == 0xFF) ? 1 : 0;
        memcpy(tx_buf, rx_buf, rx_len);
        return rx_len;

    case MODBUS_FC_READ_COILS:
        if (rx_len < 8) goto exception;
        addr  = ((uint16_t)rx_buf[2] << 8) | rx_buf[3];
        count = ((uint16_t)rx_buf[4] << 8) | rx_buf[5];
        if (count == 0 || count > 2000) goto exception;
        if (addr + count > coil_count) goto exception;

        tx_buf[0] = my_slave_id;
        tx_buf[1] = func;
        uint8_t byte_count = (count + 7) / 8;
        tx_buf[2] = byte_count;
        for (uint16_t i = 0; i < byte_count; i++) {
            uint8_t bits = 0;
            for (uint8_t b = 0; b < 8; b++) {
                uint16_t coil_idx = addr + i * 8 + b;
                if (coil_idx < addr + count && coils[coil_idx])
                    bits |= (1 << b);
            }
            tx_buf[3 + i] = bits;
        }
        resp_len = 3 + byte_count;
        modbus_append_crc(tx_buf, resp_len);
        return resp_len + 2;

    default:
        goto exception;
    }

exception:
    tx_buf[0] = my_slave_id;
    tx_buf[1] = func | 0x80;
    tx_buf[2] = MODBUS_EXC_ILLEGAL_DATA_ADDR;
    modbus_append_crc(tx_buf, 3);
    return 5;
}
