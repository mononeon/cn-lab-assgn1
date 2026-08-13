#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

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

ErrorScheme parse_scheme(const char* str) {
    if (strcmp(str, "CHECKSUM16") == 0) return SCHEME_CHECKSUM16;
    if (strcmp(str, "CRC8") == 0) return SCHEME_CRC8;
    if (strcmp(str, "CRC10") == 0) return SCHEME_CRC10;
    if (strcmp(str, "CRC16") == 0) return SCHEME_CRC16;
    if (strcmp(str, "CRC32") == 0) return SCHEME_CRC32;
    return SCHEME_UNKNOWN;
}

void print_help(const char *prog) {
    printf("Usage: %s [OPTIONS]\n", prog);
    printf("Options:\n");
    printf("  -p <port>       Port to listen on (Default: 8080)\n");
    printf("  -s <scheme>     Error detection scheme (Default: CHECKSUM16)\n");
    printf("                  Supported: CHECKSUM16, CRC8, CRC10, CRC16, CRC32\n");
    printf("  -h              Show this help page\n");
}

int main(int argc, char *argv[]) {
    const char *scheme_str = "CHECKSUM16";
    int port = DEFAULT_RECEIVER_PORT;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0) {
            print_help(argv[0]);
            return EXIT_SUCCESS;
        } else if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
            scheme_str = argv[++i];
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        }
    }

    ErrorScheme scheme = parse_scheme(scheme_str);

    if (scheme == SCHEME_UNKNOWN) {
        fprintf(stderr, "Error: Invalid scheme provided.\n");
        return EXIT_FAILURE;
    }

    // Network setup
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "WSAStartup failed.\n");
        return EXIT_FAILURE;
    }
#endif

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        return EXIT_FAILURE;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(port);

    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
#ifdef _WIN32
        closesocket(sockfd);
        WSACleanup();
#else
        close(sockfd);
#endif
        return EXIT_FAILURE;
    }

    printf("Waiting for connection on port %d...\n", port);

    DataFrame frame;
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    while (1) {
        ssize_t n = recvfrom(sockfd, (char *)&frame, sizeof(DataFrame), 0,
                             (struct sockaddr *)&client_addr, &client_len);
        if (n < 0) {
            perror("recvfrom failed");
            continue;
        }

        if (n != sizeof(DataFrame)) {
            fprintf(stderr, "[-] Received incomplete frame (%zd bytes)\n", n);
            continue;
        }

        size_t data_len = sizeof(FrameHeader) + MAX_PAYLOAD_SIZE;
        uint32_t computed_fcs = 0;

        switch (scheme) {
            case SCHEME_CHECKSUM16:
                computed_fcs = calculate_checksum16((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC8:
                computed_fcs = calculate_crc8((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC10:
                computed_fcs = calculate_crc10((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC16:
                computed_fcs = calculate_crc16((uint8_t *)&frame, data_len);
                break;
            case SCHEME_CRC32:
                computed_fcs = calculate_crc32((uint8_t *)&frame, data_len);
                break;
            default:
                break;
        }

        uint16_t length = ntohs(frame.header.length);
        
        printf("\n========================================\n");
        printf("[+] FRAME #%u Received\n", frame.header.seq_num);
        printf("    Payload : %u bytes\n", length);
        
        int is_valid = (computed_fcs == frame.fcs);
        if (is_valid) {
            printf("    Status  : %s -> [VALID]\n", scheme_str);
            printf("    Data    : \"%.*s\"\n", length, frame.payload);
        } else {
            printf("    Status  : %s -> [CORRUPTED]\n", scheme_str);
        }

    }

#ifdef _WIN32
    closesocket(sockfd);
    WSACleanup();
#else
    close(sockfd);
#endif

    return EXIT_SUCCESS;
}