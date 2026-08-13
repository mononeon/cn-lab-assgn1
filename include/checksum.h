#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stdint.h>
#include <stddef.h>

uint16_t calculate_checksum16(const uint8_t *data, size_t length);

#endif

