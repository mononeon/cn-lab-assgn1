#include "error_inject.h"
#include <stdlib.h>

// Flips exactly one random bit in the payload
void inject_single_bit_error(uint8_t *data, size_t length) {
    if (length == 0) return;
    size_t byte_idx = rand() % length;
    uint8_t bit_idx = rand() % 8;
    data[byte_idx] ^= (1 << bit_idx);
}

// Flips two bits in completely separate bytes to guarantee isolation
void inject_two_isolated_errors(uint8_t *data, size_t length) {
    if (length < 2) return;
    size_t byte1 = rand() % length;
    size_t byte2;
    
    do {
        byte2 = rand() % length;
    } while (byte1 == byte2); 
    
    data[byte1] ^= (1 << (rand() % 8));
    data[byte2] ^= (1 << (rand() % 8));
}

// Injects an odd number of errors (e.g., 3 bit flips)
void inject_odd_errors(uint8_t *data, size_t length) {
    if (length < 3) return;
    for(int i = 0; i < 3; i++) {
        size_t byte_idx = rand() % length;
        uint8_t bit_idx = rand() % 8;
        data[byte_idx] ^= (1 << bit_idx);
    }
}

// Corrupts a burst of length burst_length_bits. First and last bits are flipped, intermediate are randomized.
void inject_burst_error(uint8_t *data, size_t length, size_t burst_length_bits) {
    if (length == 0) return;
    
    size_t total_bits = length * 8;

    if (burst_length_bits == 0) {
        burst_length_bits = (rand() % 63) + 2; // Random length between 2 and 64 bits
    }

    if (burst_length_bits < 2) return;

    if (burst_length_bits > total_bits) {
        burst_length_bits = total_bits;
    }

    size_t start_bit = rand() % (total_bits - burst_length_bits + 1);
    size_t end_bit = start_bit + burst_length_bits - 1;

    // Flip first and last bit
    data[start_bit / 8] ^= (1 << (start_bit % 8));
    data[end_bit / 8] ^= (1 << (end_bit % 8));

    // Randomly flip intermediate bits
    for (size_t i = start_bit + 1; i < end_bit; i++) {
        if (rand() % 2) {
            data[i / 8] ^= (1 << (i % 8));
        }
    }
}

// Swaps two 16-bit aligned blocks. This is known to cause 16-bit Checksum to fail.
// It also has a chance to fail CRC depending on the data.
void inject_swap16_error(uint8_t *data, size_t length) {
    if (length < 4) return;
    
    // Choose two distinct 16-bit aligned block indices
    size_t num_blocks = length / 2;
    if (num_blocks < 2) return;

    size_t block1 = rand() % num_blocks;
    size_t block2;
    do {
        block2 = rand() % num_blocks;
    } while (block1 == block2);

    size_t idx1 = block1 * 2;
    size_t idx2 = block2 * 2;

    uint8_t temp0 = data[idx1];
    uint8_t temp1 = data[idx1 + 1];

    data[idx1] = data[idx2];
    data[idx1 + 1] = data[idx2 + 1];

    data[idx2] = temp0;
    data[idx2 + 1] = temp1;
}

void inject_fail_checksum16(uint8_t *data, size_t length) {
    if (length < 8) return;
    
    // Checksum-16 uses 1's complement addition. Swapping two 16-bit words perfectly defeats it.
    // We must restrict the swap to the data portion (first length - 4 bytes)
    size_t num_blocks = (length - 4) / 2;
    if (num_blocks < 2) return;

    size_t block1 = rand() % num_blocks;
    size_t block2;
    do {
        block2 = rand() % num_blocks;
    } while (block1 == block2);

    size_t idx1 = block1 * 2;
    size_t idx2 = block2 * 2;

    uint8_t temp0 = data[idx1];
    uint8_t temp1 = data[idx1 + 1];

    data[idx1] = data[idx2];
    data[idx1 + 1] = data[idx2 + 1];

    data[idx2] = temp0;
    data[idx2 + 1] = temp1;
}

void inject_fail_crc8(uint8_t *data, size_t length) {
    if (length < 6) return;
    // Restrict injection to the first length-4 bytes to avoid FCS corruption
    size_t idx = rand() % (length - 4 - 1);
    data[idx] ^= 0x01;
    data[idx + 1] ^= 0xD5;
}

void inject_fail_crc10(uint8_t *data, size_t length) {
    if (length < 7) return;
    // Restrict injection to the first length-4 bytes
    size_t idx = rand() % (length - 4 - 2);
    data[idx] ^= 0x01;
    data[idx + 1] ^= 0x8C;
    data[idx + 2] ^= 0xC0;
}

void inject_fail_crc16(uint8_t *data, size_t length) {
    if (length < 7) return;
    // Restrict injection to the first length-4 bytes
    size_t idx = rand() % (length - 4 - 2);
    data[idx] ^= 0x01;
    data[idx + 1] ^= 0x80;
    data[idx + 2] ^= 0x05;
}

void inject_fail_crc32(uint8_t *data, size_t length) {
    if (length < 9) return;
    // Restrict injection to the first length-4 bytes
    size_t idx = rand() % (length - 4 - 4);
    data[idx] ^= 0x80;
    data[idx + 1] ^= 0x20;
    data[idx + 2] ^= 0x83;
    data[idx + 3] ^= 0xB8;
    data[idx + 4] ^= 0xED;
}

// Unified wrapper to inject a specific error type into any data buffer
void apply_error(uint8_t *data, size_t length, ErrorType type) {
    if (type == ERR_NONE) return;
    
    switch (type) {
        case ERR_SINGLE:
            inject_single_bit_error(data, length);
            break;
        case ERR_ISOLATED:
            inject_two_isolated_errors(data, length);
            break;
        case ERR_ODD:
            inject_odd_errors(data, length);
            break;
        case ERR_BURST:
            inject_burst_error(data, length, 0); // 0 means use random burst length
            break;
        case ERR_SWAP16:
            inject_swap16_error(data, length);
            break;
        case ERR_FAIL_CHECKSUM16:
            inject_fail_checksum16(data, length);
            break;
        case ERR_FAIL_CRC8:
            inject_fail_crc8(data, length);
            break;
        case ERR_FAIL_CRC10:
            inject_fail_crc10(data, length);
            break;
        case ERR_FAIL_CRC16:
            inject_fail_crc16(data, length);
            break;
        case ERR_FAIL_CRC32:
            inject_fail_crc32(data, length);
            break;
        default:
            break;
    }
}