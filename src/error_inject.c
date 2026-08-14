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
        default:
            break;
    }
}