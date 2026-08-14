#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <sys/socket.h>
#endif

#include "frame.h"
#include "constants.h"
#include "checksum.h"
#include "crc.h"
#include "error_inject.h"
ErrorScheme parse_scheme(const char* str) {
    if (strcmp(str, "CHECKSUM16") == 0) return SCHEME_CHECKSUM16;
    if (strcmp(str, "CRC8") == 0) return SCHEME_CRC8;
    if (strcmp(str, "CRC10") == 0) return SCHEME_CRC10;
    if (strcmp(str, "CRC16") == 0) return SCHEME_CRC16;
    if (strcmp(str, "CRC32") == 0) return SCHEME_CRC32;
    return SCHEME_UNKNOWN;
}

ErrorType parse_error_type(const char* str) {
    if (strcmp(str, "NONE") == 0) return ERR_NONE;
    if (strcmp(str, "SINGLE") == 0) return ERR_SINGLE;
    if (strcmp(str, "ISOLATED") == 0) return ERR_ISOLATED;
    if (strcmp(str, "ODD") == 0) return ERR_ODD;
    if (strcmp(str, "BURST") == 0) return ERR_BURST;
    if (strcmp(str, "SWAP16") == 0) return ERR_SWAP16;
    if (strcmp(str, "FAIL_CHECKSUM16") == 0) return ERR_FAIL_CHECKSUM16;
    if (strcmp(str, "FAIL_CRC8") == 0) return ERR_FAIL_CRC8;
    if (strcmp(str, "FAIL_CRC10") == 0) return ERR_FAIL_CRC10;
    if (strcmp(str, "FAIL_CRC16") == 0) return ERR_FAIL_CRC16;
    if (strcmp(str, "FAIL_CRC32") == 0) return ERR_FAIL_CRC32;
    return ERR_UNKNOWN;
}

const char* scheme_to_string(ErrorScheme s) {
    switch (s) {
        case SCHEME_CHECKSUM16: return "CHECKSUM16";
        case SCHEME_CRC8: return "CRC8";
        case SCHEME_CRC10: return "CRC10";
        case SCHEME_CRC16: return "CRC16";
        case SCHEME_CRC32: return "CRC32";
        default: return "UNKNOWN";
    }
}

void print_help(const char *prog) {
    printf("Usage: %s [OPTIONS]\n", prog);
    printf("Options:\n");
    printf("  -f <file>       Input file to transmit (Required)\n");
    printf("  -d <ip>         Destination IP (Default: 127.0.0.1)\n");
    printf("  -p <port>       Destination Port (Default: 8080)\n");
    printf("  -s <scheme>     Error detection scheme (Default: CHECKSUM16)\n");
    printf("                  Supported: CHECKSUM16, CRC8, CRC10, CRC16, CRC32\n");
    printf("  -e <error>      Error injection type (Default: NONE)\n");
    printf("                  Supported: NONE, SINGLE, ISOLATED, ODD, BURST, SWAP16,\n");
    printf("                             FAIL_CHECKSUM16, FAIL_CRC8, FAIL_CRC10, FAIL_CRC16, FAIL_CRC32\n");
    printf("  -h              Show this help page\n");
}

int main(int argc, char *argv[]) {
    const char *input_file = NULL;
    const char *dest_ip = "127.0.0.1";
    const char *scheme_str = "CHECKSUM16";
    const char *err_str = "NONE";
    int port = DEFAULT_RECEIVER_PORT;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0) {
            print_help(argv[0]);
            return EXIT_SUCCESS;
        } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            input_file = argv[++i];
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            dest_ip = argv[++i];
        } else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            scheme_str = argv[++i];
        } else if (strcmp(argv[i], "-e") == 0 && i + 1 < argc) {
            err_str = argv[++i];
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        }
    }

    if (!input_file) {
        fprintf(stderr, "Error: Input file (-f) is required.\n");
        print_help(argv[0]);
        return EXIT_FAILURE;
    }

    ErrorScheme scheme = parse_scheme(scheme_str);
    ErrorType err_type = parse_error_type(err_str);

    if (scheme == SCHEME_UNKNOWN || err_type == ERR_UNKNOWN) {
        fprintf(stderr, "Error: Invalid scheme or error type provided.\n");
        return EXIT_FAILURE;
    }

    FILE *file = fopen(input_file, "rb");
    if (!file) {
        perror("Failed to open input file");
        return EXIT_FAILURE;
    }

    // Network setup
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "WSAStartup failed.\n");
        fclose(file);
        return EXIT_FAILURE;
    }
#endif

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        fclose(file);
        return EXIT_FAILURE;
    }

    struct sockaddr_in dest_addr;
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, dest_ip, &dest_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid address/ Address not supported \n");
        fclose(file);
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));
    uint8_t seq_num = 1;
    uint8_t buffer[MAX_PAYLOAD_SIZE];
    size_t bytes_read;
    int frame_count = 0;

    printf("=> Starting transmission to %s:%d\n", dest_ip, port);

    while ((bytes_read = fread(buffer, 1, MAX_PAYLOAD_SIZE, file)) > 0) {
        frame_count++;
        DataFrame frame;
        memset(&frame, 0, sizeof(DataFrame));

        // Setup Header
        uint8_t mock_src[6] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
        uint8_t mock_dst[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
        memcpy(frame.header.src_mac, mock_src, 6);
        memcpy(frame.header.dest_mac, mock_dst, 6);
        frame.header.length = htons((uint16_t)bytes_read);
        frame.header.seq_num = seq_num++;
        frame.header.flags = 0x01;

        // Payload
        memcpy(frame.payload, buffer, bytes_read);

        printf("\n========================================\n");
        printf("[+] FRAME #%u\n", frame_count);
        printf("    Payload : %zu bytes\n", bytes_read);

        // Calculate FCS
        size_t data_len = sizeof(FrameHeader) + MAX_PAYLOAD_SIZE; 
        switch (scheme) {
            case SCHEME_CHECKSUM16:
                frame.fcs = calculate_checksum16((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC8:
                frame.fcs = calculate_crc8((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC10:
                frame.fcs = calculate_crc10((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC16:
                frame.fcs = calculate_crc16((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC32:
                frame.fcs = calculate_crc32((uint8_t *)&frame, data_len);
                break;
            default:
                break;
        }

        printf("    FCS     : 0x%08X\n", frame.fcs);
        // Inject Error
        if (err_type != ERR_NONE) {
            printf("    Status  : %s error injected!\n", err_str);
            apply_error((uint8_t*)&frame, sizeof(DataFrame), err_type);
        } else {
            printf("    Status  : Clean\n");
        }

        // Transmit
        if (sendto(sockfd, (const char*)&frame, sizeof(DataFrame), 0,
                   (const struct sockaddr *)&dest_addr, sizeof(dest_addr)) < 0) {
            perror("sendto failed");
            break;
        }
               
#ifdef _WIN32
        Sleep(50); // Small delay to avoid overwhelming UDP buffer
#else
        usleep(50000);
#endif
    }

    printf("=> Transmission complete. Sent %d frames.\n", frame_count);

    fclose(file);
#ifdef _WIN32
    closesocket(sockfd);
    WSACleanup();
#else
    close(sockfd);
#endif

    return EXIT_SUCCESS;
}