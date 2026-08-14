#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "frame.h"
#include "constants.h"
#include "checksum.h"
#include "crc.h"
#include "error_inject.h"

const char* scheme_name(ErrorScheme s) {
    switch (s) {
        case SCHEME_CHECKSUM16: return "CHECKSUM16";
        case SCHEME_CRC8: return "CRC8";
        case SCHEME_CRC10: return "CRC10";
        case SCHEME_CRC16: return "CRC16";
        case SCHEME_CRC32: return "CRC32";
        default: return "UNKNOWN";
    }
}

const char* error_name(ErrorType e) {
    switch (e) {
        case ERR_NONE: return "NONE";
        case ERR_SINGLE: return "SINGLE";
        case ERR_ISOLATED: return "ISOLATED";
        case ERR_ODD: return "ODD";
        case ERR_BURST: return "BURST";
        case ERR_SWAP16: return "SWAP16";
        case ERR_FAIL_CHECKSUM16: return "FAIL_CSUM16";
        case ERR_FAIL_CRC8: return "FAIL_CRC8";
        case ERR_FAIL_CRC10: return "FAIL_CRC10";
        case ERR_FAIL_CRC16: return "FAIL_CRC16";
        case ERR_FAIL_CRC32: return "FAIL_CRC32";
        default: return "UNKNOWN";
    }
}

void evaluate_scheme(ErrorScheme scheme, ErrorType err_type, int num_iterations) {
    int undetected = 0;
    clock_t start_time = clock();
    
    size_t data_len = sizeof(FrameHeader) + MAX_PAYLOAD_SIZE;

    for (int i = 0; i < num_iterations; i++) {
        DataFrame frame;
        memset(&frame, 0, sizeof(DataFrame));
        
        for (int j = 0; j < MAX_PAYLOAD_SIZE; j++) {
            frame.payload[j] = (uint8_t)(rand() % 256);
        }

        uint32_t original_fcs = 0;

        switch (scheme) {
            case SCHEME_CHECKSUM16: original_fcs = calculate_checksum16((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC8:       original_fcs = calculate_crc8((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC10:      original_fcs = calculate_crc10((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC16:      original_fcs = calculate_crc16((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC32:      original_fcs = calculate_crc32((uint8_t *)&frame, data_len); break;
            default: break;
        }
        
        frame.fcs = original_fcs;

        apply_error((uint8_t*)&frame, sizeof(DataFrame), err_type);

        uint32_t new_fcs = 0;
        switch (scheme) {
            case SCHEME_CHECKSUM16: new_fcs = calculate_checksum16((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC8:       new_fcs = calculate_crc8((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC10:      new_fcs = calculate_crc10((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC16:      new_fcs = calculate_crc16((uint8_t *)&frame, data_len); break;
            case SCHEME_CRC32:      new_fcs = calculate_crc32((uint8_t *)&frame, data_len); break;
            default: break;
        }

        if (err_type != ERR_NONE && new_fcs == original_fcs) {
            undetected++;
        }
    }

    clock_t end_time = clock();
    double time_taken = ((double)(end_time - start_time)) / CLOCKS_PER_SEC;

    double detection_rate = 100.0;
    if (err_type != ERR_NONE) {
        detection_rate = 100.0 * (1.0 - ((double)undetected / num_iterations));
    }

    printf("| %-12s | %-10s | %13d | %15.4f | %13.4f%% |\n", 
           scheme_name(scheme), error_name(err_type), num_iterations, time_taken, detection_rate);
}

void print_help(const char *prog) {
    printf("Usage: %s [OPTIONS]\n", prog);
    printf("Options:\n");
    printf("  -n <number>     Number of iterations per scheme (Default: 1000000)\n");
    printf("  -h              Show this help page\n");
}

int main(int argc, char *argv[]) {
    int num_iterations = 1000000;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0) {
            print_help(argv[0]);
            return EXIT_SUCCESS;
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            num_iterations = atoi(argv[++i]);
            if (num_iterations <= 0) num_iterations = 1;
        }
    }

    srand((unsigned int)time(NULL));

    printf("=========================================================================\n");
    printf("                ERROR DETECTION SCHEME EVALUATION                        \n");
    printf("=========================================================================\n");
    printf("| Scheme       | Error Type | Iterations    | Time Taken (s)  | Detection Rate |\n");
    printf("|--------------|------------|---------------|-----------------|----------------|\n");

    ErrorScheme schemes[] = { SCHEME_CHECKSUM16, SCHEME_CRC8, SCHEME_CRC10, SCHEME_CRC16, SCHEME_CRC32 };
    ErrorType errors[] = { 
        ERR_NONE, ERR_SINGLE, ERR_ISOLATED, ERR_ODD, ERR_BURST, ERR_SWAP16,
        ERR_FAIL_CHECKSUM16, ERR_FAIL_CRC8, ERR_FAIL_CRC10, ERR_FAIL_CRC16, ERR_FAIL_CRC32 
    }; 

    for (int s = 0; s < 5; s++) {
        for (int e = 0; e < 11; e++) {
            evaluate_scheme(schemes[s], errors[e], num_iterations);
        }
    }

    printf("=========================================================================\n");

    return EXIT_SUCCESS;
}