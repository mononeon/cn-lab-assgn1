#include "crc.h"

// CRC-8: x^8 + x^7 + x^6 + x^4 + x^2 + 1 (Hex: 0xD5)
uint8_t calculate_crc8(const uint8_t *data, size_t length) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) crc = (crc << 1) ^ CRC8_POLY;
            else crc <<= 1;
        }
    }
    return crc;
}

// CRC-10: x^10 + x^9 + x^5 + x^4 + x + 1 (Hex: 0x233)
uint16_t calculate_crc10(const uint8_t *data, size_t length) {
    uint16_t crc = 0x0000;
    for (size_t i = 0; i < length; i++) {
        crc ^= ((uint16_t)data[i] << 8); 
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) crc = (crc << 1) ^ (CRC10_POLY << 6);
            else crc <<= 1;
        }
    }
    return (crc >> 6) & 0x03FF;
}

// CRC-16: x^16 + x^15 + x^2 + 1 (Hex: 0x8005)
uint16_t calculate_crc16(const uint8_t *data, size_t length) {
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0; i < length; i++) {
        crc ^= ((uint16_t)data[i] << 8);
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) crc = (crc << 1) ^ CRC16_POLY;
            else crc <<= 1;
        }
    }
    return ~crc;
}

// CRC-32: x^32 + x^26 + x^23 + x^22 + x^16 + x^12 + x^11 + x^10 + x^8 + x^7 + x^5 + x^4 + x^2 + x + 1 (Hex: 0xEDB88320 reversed)
uint32_t calculate_crc32(const uint8_t *data, size_t length) {
    uint32_t crc = CRC32_INIT;
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ CRC32_POLY;
            else crc >>= 1;
        }
    }
    return ~crc;
}