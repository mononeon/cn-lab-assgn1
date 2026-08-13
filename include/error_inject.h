#ifndef ERROR_INJECT_H
#define ERROR_INJECT_H

#include <stdint.h>
#include <stddef.h>

#include "constants.h"

void inject_single_bit_error(uint8_t *data, size_t length);
void inject_two_isolated_errors(uint8_t *data, size_t length);
void inject_odd_errors(uint8_t *data, size_t length);
void inject_burst_error(uint8_t *data, size_t length, size_t burst_length);

void apply_error(uint8_t *data, size_t length, ErrorType type);

#endif
