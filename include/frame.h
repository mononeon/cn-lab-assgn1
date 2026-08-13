#ifndef FRAME_H
#define FRAME_H

#include <stdint.h>
#include "constants.h"

/* struct packing macros. */
#ifdef _MSC_VER
    /* MSVC */
    #pragma pack(push, 1)
    #define PACKED
#else
    /* GCC or Clang */
    #define PACKED __attribute__((__packed__))
#endif

/* 
 * Frame Header (16 bytes total)
 *      Source MAC (6 bytes)
 *      Destination MAC (6 bytes)
 *      Length (2 bytes)
 *      Sequence Number (1 byte)
 *      Control Flags (Data, ACK, NAK, ..) (1 byte) 
 */
typedef struct PACKED {
    uint8_t src_mac[6];
    uint8_t dest_mac[6];
    uint16_t length;
    uint8_t seq_num;
    uint8_t flags;
} FrameHeader;

/* 
 * DataFrame (64 bytes total)
 *      Header (16 bytes)
 *      Payload (44 bytes)
 *      FCS (4 bytes)
 */
typedef struct PACKED {
    FrameHeader header;
    uint8_t payload[MAX_PAYLOAD_SIZE];
    uint32_t fcs;
} DataFrame;

/* Restore packing for MSVC */
#ifdef _MSC_VER
    #pragma pack(pop)
#endif

#endif /* FRAME_H */
