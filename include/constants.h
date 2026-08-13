#ifndef CONSTANTS_H
#define CONSTANTS_H

#define DEFAULT_RECEIVER_PORT 8080
#define MAX_PAYLOAD_SIZE 44
#define FRAME_SIZE 64

typedef enum {
    SCHEME_UNKNOWN = -1,
    SCHEME_CHECKSUM16 = 0,
    SCHEME_CRC8,
    SCHEME_CRC10,
    SCHEME_CRC16,
    SCHEME_CRC32,
    NUM_SCHEMES
} ErrorScheme;

typedef enum {
    ERR_UNKNOWN = -1,
    ERR_NONE = 0,
    ERR_SINGLE,
    ERR_ISOLATED,
    ERR_ODD,
    ERR_BURST,
    NUM_ERRORS
} ErrorType;

#endif /* CONSTANTS_H */
