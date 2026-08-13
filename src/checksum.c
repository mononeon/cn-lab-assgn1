#include "checksum.h"

uint16_t calculate_checksum16(const uint8_t *data, size_t length) {
    uint32_t sum = 0;
    const uint16_t *ptr = (const uint16_t *)data;
    
    while (length > 1) {
        sum += *ptr++;
        length -= 2;
    }

    if (length > 0) {
        uint16_t leftover = 0;
        *(uint8_t *)&leftover = *(const uint8_t *)ptr;
        sum += leftover;
    }

    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }

    return (uint16_t)(~sum);
}

