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

// Corrupts a contiguous sequence of bytes
void inject_burst_error(uint8_t *data, size_t length, size_t burst_length) {
    if (length == 0 || burst_length == 0) return;
    size_t start_byte = rand() % length;
    
    for (size_t i = 0; i < burst_length && (start_byte + i) < length; i++) {
        data[start_byte + i] ^= 0xFF; // Invert the entire byte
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
            inject_burst_error(data, length, 5); // Default burst length 5
            break;
        default:
            break;
    }
}