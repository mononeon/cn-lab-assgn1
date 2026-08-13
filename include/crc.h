#ifndef CRC_H
#define CRC_H

#include <stdint.h>
#include <stddef.h>

/* CRC Polynomial Constants */
#define CRC8_POLY   0xD5
#define CRC10_POLY  0x233
#define CRC16_POLY  0x8005
#define CRC32_POLY  0xEDB88320

#define CRC16_INIT  0xFFFF
#define CRC32_INIT  0xFFFFFFFF

// Standard CRC generator polynomials
uint8_t  calculate_crc8(const uint8_t *data, size_t length);
uint16_t calculate_crc10(const uint8_t *data, size_t length);
uint16_t calculate_crc16(const uint8_t *data, size_t length);
uint32_t calculate_crc32(const uint8_t *data, size_t length);

#endif