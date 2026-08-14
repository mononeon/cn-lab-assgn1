<style>
  /* Targets only inline code, leaving your block code alone */
  :not(pre) > code {
    color: #333333 !important; 
    background-color: #f4f4f4 !important;
  }
</style>

# Computer Networks Lab Report

**Name:** Rupam Maiti  
**Roll No:** 002410501014   
**Department:** BCSE  
**Semester:** 3rd Year, 1st Semester  
**Assignment Number:** 1  
**Problem Statement:** Design and implementation of an error detection module which has two schemes — Checksum and Cyclic Redundancy Check (CRC).

---

## 1. Design

### 1.1 Purpose

The purpose of this program is to implement and evaluate two error detection schemes — **16-bit Checksum** and **Cyclic Redundancy Check (CRC)** — over a simulated network. The system consists of three programs:

- A **Sender** that reads a file, splits the data into fixed-size frames, computes a Frame Check Sequence (FCS) using the chosen scheme, optionally injects errors into the frame, and transmits it over a UDP socket.
- A **Receiver** that listens on a UDP port, receives frames, recalculates the FCS, and determines whether each frame is valid (accepted) or corrupted (rejected).
- An **Evaluator** that benchmarks all error detection schemes against all error types by running configurable number of iterations, measuring CPU execution time and detection rates.

The program is written in C and supports compilation with GCC, Clang, and MSVC. It supports both Windows (using Winsock2) and Linux (using POSIX sockets) through conditional compilation (`#ifdef _WIN32`), and handles compiler-specific struct packing for all three compilers (`__attribute__((packed))` for GCC/Clang, `#pragma pack` for MSVC).

### 1.2 Structure

The project is organized into separate source and header files, with shared modules compiled as object files and linked into each executable.

**Project Directory:**
```
error-detection/
├── include/
│   ├── frame.h            # DataFrame and FrameHeader struct definitions
│   ├── constants.h        # Macros (MAX_PAYLOAD_SIZE, FRAME_SIZE) and enums
│   ├── checksum.h         # Checksum-16 function prototype
│   ├── crc.h              # CRC polynomial constants and function prototypes
│   └── error_inject.h     # Error injection function prototypes
├── src/
│   ├── sender.c           # Sender program
│   ├── receiver.c         # Receiver program
│   ├── evaluate.c         # Evaluator/benchmarking program
│   ├── checksum.c         # Checksum-16 implementation
│   ├── crc.c              # CRC-8, CRC-10, CRC-16, CRC-32 implementations
│   └── error_inject.c     # Error injection functions
├── bin/                   # Compiled binaries and object files
├── Makefile               # Build system
└── README.md
```

**Data Flow:**

```mermaid
%%{init: {'theme': 'neutral'}}%%
flowchart LR
    subgraph Sender [Sender]
        direction TB
        A["Input File"] --> B["Read in 44-byte chunks"]
        B --> C["Build DataFrame (64 bytes)"]
        C --> D["Compute FCS"]
        D --> E{"Inject Error?"}
        E -- "Yes" --> F["apply_error()"]
        E -- "No" --> G["Clean Frame"]
        F --> H["sendto() via UDP"]
        G --> H
    end

    subgraph Receiver [Receiver]
        direction TB
        I["Receiver recvfrom()"] --> J["Recompute FCS"]
        J --> K{"FCS Match?"}
        K -- "Yes" --> L["VALID"]
        K -- "No" --> M["CORRUPTED"]
    end

    H -- "Network" --> I
```

### 1.3 Frame Structure

The frame is a fixed-size 64-byte struct. Compiler-level struct packing (`__attribute__((packed))` on GCC, `#pragma pack` on MSVC) is used to prevent any padding bytes, so the struct has the same binary layout on all platforms.

The frame consists of three parts:

| Part | Field | Size | Description |
|---|---|---|---|
| **Header** | `src_mac` | 6 bytes | Source MAC address (simulated) |
| | `dest_mac` | 6 bytes | Destination MAC address (simulated) |
| | `length` | 2 bytes | Actual payload length (stored in network byte order) |
| | `seq_num` | 1 byte | Sequence number of the frame |
| | `flags` | 1 byte | Control flags |
| **Payload** | `payload` | 44 bytes | Data read from the input file |
| **FCS** | `fcs` | 4 bytes | Frame Check Sequence (computed by the chosen scheme) |
| | **Total** | **64 bytes** | |

These sizes are defined in `constants.h`:
```
#define MAX_PAYLOAD_SIZE 44
#define FRAME_SIZE 64
```

### 1.4 Input and Output

**Sender Input (command-line flags):**
- `-f <file>` — Input file to transmit (required)
- `-d <ip>` — Destination IP (default: `127.0.0.1`)
- `-p <port>` — Destination port (default: `8080`)
- `-s <scheme>` — `CHECKSUM16`, `CRC8`, `CRC10`, `CRC16`, or `CRC32` (default: `CHECKSUM16`)
- `-e <error>` — `NONE`, `SINGLE`, `ISOLATED`, `ODD`, or `BURST` (default: `NONE`)

**Sender Output:** For each frame, prints the frame number, payload size, computed FCS, and whether an error was injected.

**Receiver Input (command-line flags):**
- `-p <port>` — Port to listen on (default: `8080`)
- `-s <scheme>` — Scheme to use for verification (default: `CHECKSUM16`)

**Receiver Output:** For each received frame, prints the frame number, payload size, validation status (`VALID` or `CORRUPTED`), and the extracted text data (only if valid).

**Evaluator Input:**
- `-n <number>` — Number of iterations per scheme/error combination (default: `1000000`)

**Evaluator Output:** A formatted table showing scheme, error type, iterations, CPU time, and detection rate for all 25 combinations (5 schemes × 5 error types).

---

## 2. Implementation

### 2.1 Checksum-16

The checksum is computed by treating the input data as a sequence of 16-bit words, summing them in a 32-bit accumulator, folding any carry bits back into the lower 16 bits, and taking the one's complement of the result.

```
uint16_t calculate_checksum16(const uint8_t *data, size_t length) {
    uint32_t sum = 0;
    const uint16_t *ptr = (const uint16_t *)data;

    while (length > 1) {
        sum += *ptr++;
        length -= 2;
    }

    // Handle leftover byte (if data length is odd)
    if (length > 0) {
        uint16_t leftover = 0;
        *(uint8_t *)&leftover = *(const uint8_t *)ptr;
        sum += leftover;
    }

    // Fold carry bits back into 16 bits
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }

    return (uint16_t)(~sum);
}
```

The 32-bit accumulator is necessary because adding two 16-bit values can produce a 17-bit result. The carry-folding loop ensures all overflow bits are added back in. The final `~sum` produces the one's complement.

### 2.2 CRC Implementations

All four CRC variants use bitwise polynomial long division. For each input byte, the byte is XORed into the CRC register, and then 8 bit-shift iterations are performed. If the high bit is set, the register is XORed with the generator polynomial.

The generator polynomials are defined in `crc.h`:
```
#define CRC8_POLY   0xD5       // x^8 + x^7 + x^6 + x^4 + x^2 + 1
#define CRC10_POLY  0x233      // x^10 + x^9 + x^5 + x^4 + x + 1
#define CRC16_POLY  0x8005     // x^16 + x^15 + x^2 + 1
#define CRC32_POLY  0xEDB88320 // x^32 + x^26 + x^23 + x^22 + x^16 + x^12 + x^11 + x^10 + x^8 + x^7 + x^5 + x^4 + x^2 + x + 1 (reflected)
```

**CRC-8:** Operates on an 8-bit register. Initialized to `0x00`. Checks the MSB (`& 0x80`) and shifts left.
```
uint8_t calculate_crc8(const uint8_t *data, size_t length) 
    uint8_t crc = 0x00;
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) crc = (crc << 1) ^ CRC8_POLY;
            else crc <<= 1;
        }
    }
    return crc;
}
```

**CRC-10:** Uses a 16-bit register because a 10-bit value does not fit in 8 bits. The polynomial is left-shifted by 6 bits (`CRC10_POLY << 6`) to align within the 16-bit register. The final result is right-shifted by 6 and masked to 10 bits (`& 0x03FF`).

```
uint16_t calculate_crc10(const uint8_t *data, size_t length) {
    uint16_t crc = 0x0000;
    for (size_t i = 0; i < length; i++) {
        crc ^= ((uint16_t)data[i] << 8); 
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) crc = (crc << 1) ^ (CRC10_POLY << 6);
            else crc <<= 1;
        }
    }
    return (crc >> 6) & 0x03FF;
}
```

**CRC-16:** Uses a 16-bit register initialized to `0xFFFF`. The result is one's complemented (`~crc`).

```
uint16_t calculate_crc16(const uint8_t *data, size_t length) {
    uint16_t crc = CRC16_INIT;
    for (size_t i = 0; i < length; i++) {
        crc ^= ((uint16_t)data[i] << 8);
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) crc = (crc << 1) ^ CRC16_POLY;
            else crc <<= 1;
        }
    }
    return ~crc;
}
```

**CRC-32:** Uses a 32-bit register initialized to `0xFFFFFFFF`. Unlike the other CRCs, it uses a **reflected** (LSB-first) algorithm — it checks the LSB (`& 1`) and shifts right. The polynomial `0xEDB88320` is already in reflected form. The result is one's complemented.

```
uint32_t calculate_crc32(const uint8_t *data, size_t length) {
    uint32_t crc = CRC32_INIT;  // 0xFFFFFFFF
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ CRC32_POLY;
            else crc >>= 1;
        }
    }
    return ~crc;
}
```

### 2.3 Error Injection Module

The error injection module (`error_inject.c`) provides four error patterns. Each function takes a raw byte buffer and its length, and flips bits at random positions using `rand()`.

| Function | Error Type | What it does |
|---|---|---|
| `inject_single_bit_error()` | `SINGLE` | Picks 1 random byte, flips 1 random bit in it |
| `inject_two_isolated_errors()` | `ISOLATED` | Picks 2 different random bytes, flips 1 random bit in each |
| `inject_odd_errors()` | `ODD` | Flips 3 random bits (at random byte and bit positions) |
| `inject_burst_error()` | `BURST` | Starting at a random byte, flips first and last bits of a random 2–64 bit range, randomly flipping intermediate bits |
| `inject_swap16_error()` | `SWAP16` | Swaps two distinct 16-bit aligned blocks. Used to test basic collisions. |
| `inject_fail_checksum16()` | `FAIL_CHECKSUM16` | Swaps two distinct 16-bit aligned blocks (same as `SWAP16`), perfectly defeating 1's complement addition. |
| `inject_fail_crc8()` | `FAIL_CRC8` | XORs consecutive bytes with `[0x01, 0xD5]` to inject a multiple of the CRC-8 polynomial, defeating CRC-8. |
| `inject_fail_crc10()` | `FAIL_CRC10` | XORs consecutive bytes with `[0x01, 0x8C, 0xC0]`, completely defeating CRC-10. |
| `inject_fail_crc16()` | `FAIL_CRC16` | XORs consecutive bytes with `[0x01, 0x80, 0x05]`, completely defeating CRC-16. |
| `inject_fail_crc32()` | `FAIL_CRC32` | XORs consecutive bytes with `[0x80, 0x20, 0x83, 0xB8, 0xED]`, completely defeating CRC-32. |

A unified `apply_error()` function dispatches to the appropriate injector based on the `ErrorType` enum:

```
void apply_error(uint8_t *data, size_t length, ErrorType type) {
    if (type == ERR_NONE) return;
    switch (type) {
        case ERR_SINGLE:   inject_single_bit_error(data, length);    break;
        case ERR_ISOLATED: inject_two_isolated_errors(data, length); break;
        case ERR_ODD:      inject_odd_errors(data, length);          break;
        case ERR_BURST:    inject_burst_error(data, length, 0);      break; // 0 = random length
        case ERR_SWAP16:   inject_swap16_error(data, length);        break;
        case ERR_FAIL_CHECKSUM16: inject_fail_checksum16(data, length); break;
        case ERR_FAIL_CRC8:       inject_fail_crc8(data, length);       break;
        case ERR_FAIL_CRC10:      inject_fail_crc10(data, length);      break;
        case ERR_FAIL_CRC16:      inject_fail_crc16(data, length);      break;
        case ERR_FAIL_CRC32:      inject_fail_crc32(data, length);      break;
        default: break;
    }
}
```

The error injection is applied to the **entire 64-byte frame** simulating real-world channel noise.

### 2.4 Sender Program

The sender (`sender.c`) performs the following steps:

1. Parses command-line arguments for file path, destination IP/port, scheme, and error type.
2. Opens the input file and reads it in chunks of `MAX_PAYLOAD_SIZE` (44 bytes).
3. For each chunk, builds a `DataFrame`: fills in the header fields (mock MAC addresses, payload length in network byte order via `htons()`, sequence number, flags), and copies the data into the payload.
4. Computes the FCS over the header + payload portion (60 bytes) using the selected scheme, and stores it in the `fcs` field.
5. If error injection is enabled, calls `apply_error()` on the entire 64-byte frame.
6. Sends the frame to the receiver using `sendto()` over a UDP socket.
7. Adds a small delay (50ms) between frames to avoid overwhelming the UDP buffer.

```
while ((bytes_read = fread(buffer, 1, MAX_PAYLOAD_SIZE, file)) > 0) {
    DataFrame frame;
    memset(&frame, 0, sizeof(DataFrame));

    frame.header.length = htons((uint16_t)bytes_read);
    frame.header.seq_num = seq_num++;
    frame.header.flags = 0x01;
    memcpy(frame.payload, buffer, bytes_read);

    // Compute FCS over header + payload (60 bytes)
    size_t data_len = sizeof(FrameHeader) + MAX_PAYLOAD_SIZE;
    frame.fcs = calculate_crc32((uint8_t *)&frame, data_len);

    // Error Injection
    if (err_type != ERR_NONE) {
        apply_error((uint8_t*)&frame, sizeof(DataFrame), err_type);
    }

    sendto(sockfd, (const char*)&frame, sizeof(DataFrame), 0, ...);
}
```

### 2.5 Receiver Program

The receiver (`receiver.c`) performs the following steps:

1. Parses command-line arguments for port and scheme.
2. Creates a UDP socket and binds it to the specified port using `bind()`.
3. Enters an infinite loop, calling `recvfrom()` to receive 64-byte frames.
4. For each received frame, recalculates the FCS over the header + payload (60 bytes) using the same scheme.
5. Compares the computed FCS against the `fcs` field in the received frame.
6. If they match, prints `VALID` along with the extracted payload text. If they don't match, prints `CORRUPTED`.

```
while (1) {
    ssize_t n = recvfrom(sockfd, (char *)&frame, sizeof(DataFrame), 0, ...);

    size_t data_len = sizeof(FrameHeader) + MAX_PAYLOAD_SIZE;
    uint32_t computed_fcs = calculate_crc32((uint8_t *)&frame, data_len);

    uint16_t length = ntohs(frame.header.length);
    int is_valid = (computed_fcs == frame.fcs);

    if (is_valid) {
        printf("    Status  : CRC32 -> [VALID]\n");
        printf("    Data    : \"%.*s\"\n", length, frame.payload);
    } else {
        printf("    Status  : CRC32 -> [CORRUPTED]\n");
    }
}
```

The payload length stored in the header uses network byte order (`htons` on sender, `ntohs` on receiver) so the actual number of valid bytes is correctly interpreted even if the sender and receiver are on systems with different endianness.

### 2.6 Evaluator Program

The evaluator (`evaluate.c`) tests all 5 schemes × 5 error types = 25 combinations. For each combination, it runs $N$ iterations (configurable via the `-n` flag):

1. Creates a `DataFrame` with a random payload (each byte set to `rand() % 256`).
2. Computes the original FCS and stores it in the frame.
3. Calls `apply_error()` to inject the specified error type into the entire frame.
4. Recomputes the FCS and compares it to the original. If they still match despite the error, it counts as an **undetected** error.
5. After all iterations, calculates the detection rate as `100 × (1 - undetected / N)` and the CPU time using `clock()`.

The results are printed as a formatted table.

### 2.7 Build System

The `Makefile` compiles the shared modules (`checksum.c`, `crc.c`, `error_inject.c`) into object files, then links them with each executable. It detects Windows via the `OS` environment variable and adds `-lws2_32` (Winsock library) when needed. The `clean` target handles directory removal on both Windows (`rmdir /s /q`) and Linux (`rm -rf`).

---

## 3. Test Cases

First, we set up the environment, create the input file, and compile the project.

```
PS error-detection> echo "Network Lab Assignment 1: Design and implementation of an error detection module which has two schemes - Checksum and Cyclic Redundancy Check (CRC)." > input.txt
PS error-detection (main)> mingw32-make
gcc -Wall -Wextra -Iinclude -O2 -c src/crc.c -o bin/crc.o
gcc -Wall -Wextra -Iinclude -O2 -c src/error_inject.c -o bin/error_inject.o
gcc -Wall -Wextra -Iinclude -O2 src/sender.c bin/checksum.o bin/crc.o bin/error_inject.o -o bin/sender -lws2_32
gcc -Wall -Wextra -Iinclude -O2 src/receiver.c bin/checksum.o bin/crc.o bin/error_inject.o -o bin/receiver -lws2_32
gcc -Wall -Wextra -Iinclude -O2 src/evaluate.c bin/checksum.o bin/crc.o bin/error_inject.o -o bin/evaluate -lws2_32
```

### Test Case 1: No Error Injection (Clean Transmission)

**Receiver:**
```
PS error-detection (main)> ./bin/receiver -s CRC32
Waiting for connection on port 8080...

========================================
[+] FRAME #1 Received
    Payload : 44 bytes
    Status  : CRC32 -> [VALID]
    Data    : "Network Lab Assignment 1: Design and impleme"

========================================
[+] FRAME #2 Received
    Payload : 44 bytes
    Status  : CRC32 -> [VALID]
    Data    : "ntation of an error detection module which h"

========================================
[+] FRAME #3 Received
    Payload : 44 bytes
    Status  : CRC32 -> [VALID]
    Data    : "as two schemes - Checksum and Cyclic Redunda"

========================================
[+] FRAME #4 Received
    Payload : 20 bytes
    Status  : CRC32 -> [VALID]
    Data    : "ncy Check (CRC).
"
```

**Sender:**
```
PS error-detection (main)> ./bin/sender -f input.txt -s CRC32 -e NONE
=> Starting transmission to 127.0.0.1:8080

========================================
[+] FRAME #1
    Payload : 44 bytes
    FCS     : 0x35188E6E
    Status  : Clean

========================================
[+] FRAME #2
    Payload : 44 bytes
    FCS     : 0xB48E6FC4
    Status  : Clean

========================================
[+] FRAME #3
    Payload : 44 bytes
    FCS     : 0xA8600C21
    Status  : Clean

========================================
[+] FRAME #4
    Payload : 20 bytes
    FCS     : 0xD1D7EF5D
    Status  : Clean
=> Transmission complete. Sent 4 frames.
```

### Test Case 2: Single-Bit Error

**Receiver:**
```
PS error-detection (main)> ./bin/receiver -s CRC32
Waiting for connection on port 8080...

========================================
[+] FRAME #1 Received
    Payload : 44 bytes
    Status  : CRC32 -> [CORRUPTED]

========================================
[+] FRAME #2 Received
    Payload : 44 bytes
    Status  : CRC32 -> [CORRUPTED]

========================================
[+] FRAME #3 Received
    Payload : 44 bytes
    Status  : CRC32 -> [CORRUPTED]

========================================
[+] FRAME #4 Received
    Payload : 20 bytes
    Status  : CRC32 -> [CORRUPTED]
```

**Sender:**
```
PS error-detection (main)> ./bin/sender -f input.txt -s CRC32 -e SINGLE
=> Starting transmission to 127.0.0.1:8080

========================================
[+] FRAME #1
    Payload : 44 bytes
    FCS     : 0x35188E6E
    Status  : SINGLE error injected!

========================================
[+] FRAME #2
    Payload : 44 bytes
    FCS     : 0xB48E6FC4
    Status  : SINGLE error injected!

========================================
[+] FRAME #3
    Payload : 44 bytes
    FCS     : 0xA8600C21
    Status  : SINGLE error injected!

========================================
[+] FRAME #4
    Payload : 20 bytes
    FCS     : 0xD1D7EF5D
    Status  : SINGLE error injected!
=> Transmission complete. Sent 4 frames.
```

### Test Case 3: Two Isolated Single-Bit Errors

**Receiver:**
```
PS error-detection (main)> ./bin/receiver -s CRC16
Waiting for connection on port 8080...

========================================
[+] FRAME #1 Received
    Payload : 44 bytes
    Status  : CRC16 -> [CORRUPTED]

========================================
[+] FRAME #2 Received
    Payload : 44 bytes
    Status  : CRC16 -> [CORRUPTED]

========================================
[+] FRAME #3 Received
    Payload : 44 bytes
    Status  : CRC16 -> [CORRUPTED]

========================================
[+] FRAME #4 Received
    Payload : 20 bytes
    Status  : CRC16 -> [CORRUPTED]
```

**Sender:**
```
PS error-detection (main)> ./bin/sender -f input.txt -s CRC16 -e ISOLATED
=> Starting transmission to 127.0.0.1:8080

========================================
[+] FRAME #1
    Payload : 44 bytes
    FCS     : 0x82C4
    Status  : ISOLATED error injected!

========================================
[+] FRAME #2
    Payload : 44 bytes
    FCS     : 0x1A22
    Status  : ISOLATED error injected!

========================================
[+] FRAME #3
    Payload : 44 bytes
    FCS     : 0xB39F
    Status  : ISOLATED error injected!

========================================
[+] FRAME #4
    Payload : 20 bytes
    FCS     : 0x05E1
    Status  : ISOLATED error injected!
=> Transmission complete. Sent 4 frames.
```

### Test Case 4: Odd Number of Errors

**Receiver:**
```
PS error-detection (main)> ./bin/receiver -s CRC8
Waiting for connection on port 8080...

========================================
[+] FRAME #1 Received
    Payload : 44 bytes
    Status  : CRC8 -> [CORRUPTED]
    
========================================
[+] FRAME #2 Received
    Payload : 44 bytes
    Status  : CRC8 -> [CORRUPTED]
    
========================================
[+] FRAME #3 Received
    Payload : 44 bytes
    Status  : CRC8 -> [CORRUPTED]
    
========================================
[+] FRAME #4 Received
    Payload : 20 bytes
    Status  : CRC8 -> [CORRUPTED]
```

**Sender:**
```
PS error-detection (main)> ./bin/sender -f input.txt -s CRC8 -e ODD
=> Starting transmission to 127.0.0.1:8080

========================================
[+] FRAME #1
    Payload : 44 bytes
    FCS     : 0x4A
    Status  : ODD error injected!

========================================
[+] FRAME #2
    Payload : 44 bytes
    FCS     : 0x9B
    Status  : ODD error injected!

========================================
[+] FRAME #3
    Payload : 44 bytes
    FCS     : 0xF2
    Status  : ODD error injected!

========================================
[+] FRAME #4
    Payload : 20 bytes
    FCS     : 0x17
    Status  : ODD error injected!
=> Transmission complete. Sent 4 frames.
```

### Test Case 5: Burst Error

**Receiver:**
```
PS error-detection (main)> ./bin/receiver -s CRC32
Waiting for connection on port 8080...

========================================
[+] FRAME #1 Received
    Payload : 44 bytes
    Status  : CRC32 -> [CORRUPTED]

========================================
[+] FRAME #2 Received
    Payload : 44 bytes
    Status  : CRC32 -> [CORRUPTED]

========================================
[+] FRAME #3 Received
    Payload : 44 bytes
    Status  : CRC32 -> [CORRUPTED]

========================================
[+] FRAME #4 Received
    Payload : 20 bytes
    Status  : CRC32 -> [CORRUPTED]
```

**Sender:**
```
PS error-detection (main)> ./bin/sender -f input.txt -s CRC32 -e BURST
=> Starting transmission to 127.0.0.1:8080

========================================
[+] FRAME #1
    Payload : 44 bytes
    FCS     : 0x35188E6E
    Status  : BURST error injected!

========================================
[+] FRAME #2
    Payload : 44 bytes
    FCS     : 0xB48E6FC4
    Status  : BURST error injected!

========================================
[+] FRAME #3
    Payload : 44 bytes
    FCS     : 0xA8600C21
    Status  : BURST error injected!

========================================
[+] FRAME #4
    Payload : 20 bytes
    FCS     : 0xD1D7EF5D
    Status  : BURST error injected!
=> Transmission complete. Sent 4 frames.
```

### Test Case 6: Cross-Platform Test (WSL2/Windows → Termux/Android)

**Termux (Android) - Receiver setup:**
```
~/cn-lab-assgn1 $ ifconfig
Warning: cannot open /proc/net/dev (Permission denied). Limited output.
ap0: flags=4163<UP,BROADCAST,RUNNING,MULTICAST>  mtu 1500
        inet 172.22.226.205  netmask 255.255.255.0  broadcast 172.22.226.255
        unspec 00-00-00-00-00-00-00-00-00-00-00-00-00-00-00-00  txqueuelen 1000  (UNSPEC)

lo: flags=73<UP,LOOPBACK,RUNNING>  mtu 65536
        inet 127.0.0.1  netmask 255.0.0.0
        unspec 00-00-00-00-00-00-00-00-00-00-00-00-00-00-00-00  txqueuelen 1000  (UNSPEC)

v4-ccmni1: flags=4305<UP,POINTOPOINT,RUNNING,NOARP,MULTICAST>  mtu 1372
        inet 192.0.0.4  netmask 255.255.255.255  destination 192.0.0.4
        unspec 00-00-00-00-00-00-00-00-00-00-00-00-00-00-00-00  txqueuelen 500  (UNSPEC)

~/cn-lab-assgn1 $ ./bin/receiver -s CRC32
Waiting for connection on port 8080...

========================================
[+] FRAME #1 Received
    Payload : 44 bytes
    Status  : CRC32 -> [VALID]
    Data    : "Network Lab Assignment 1: Design and impleme"
...
```

**WSL2 (Windows) - Sender execution:**
```
user@wsl:~/cn-lab-assgn1$ ./bin/sender -f input.txt -d 172.22.226.205 -p 8080 -s CRC32 -e NONE
=> Starting transmission to 172.22.226.205:8080

========================================
[+] FRAME #1
    Payload : 44 bytes
    FCS     : 0x35188E6E
    Status  : Clean
...
```

---

## 4. Results

### 4.1 Evaluator Benchmark (N = 100,000 iterations)

The following results were obtained by running `./bin/evaluate -n 100000`:

| Scheme | Error Type | Iterations | Time (s) | Detection Rate |
|---|---|---|---|---|
| CHECKSUM16 | NONE | 100,000 | 0.0250 | 100.0000% |
| CHECKSUM16 | SINGLE | 100,000 | 0.0270 | 93.7490% |
| CHECKSUM16 | ISOLATED | 100,000 | 0.0290 | 97.1160% |
| CHECKSUM16 | ODD | 100,000 | 0.0290 | 99.2050% |
| CHECKSUM16 | BURST | 100,000 | 0.0610 | 98.3820% |
| CRC-8 | NONE | 100,000 | 0.0380 | 100.0000% |
| CRC-8 | SINGLE | 100,000 | 0.0410 | 93.7770% |
| CRC-8 | ISOLATED | 100,000 | 0.0440 | 98.8940% |
| CRC-8 | ODD | 100,000 | 0.0440 | 99.8080% |
| CRC-8 | BURST | 100,000 | 0.0750 | 98.1010% |
| CRC-10 | NONE | 100,000 | 0.0480 | 100.0000% |
| CRC-10 | SINGLE | 100,000 | 0.0500 | 93.5940% |
| CRC-10 | ISOLATED | 100,000 | 0.0500 | 99.7100% |
| CRC-10 | ODD | 100,000 | 0.0520 | 99.9440% |
| CRC-10 | BURST | 100,000 | 0.0840 | 98.3290% |
| CRC-16 | NONE | 100,000 | 0.0480 | 100.0000% |
| CRC-16 | SINGLE | 100,000 | 0.0490 | 93.6410% |
| CRC-16 | ISOLATED | 100,000 | 0.0500 | 99.7080% |
| CRC-16 | ODD | 100,000 | 0.0520 | 99.9370% |
| CRC-16 | BURST | 100,000 | 0.0840 | 98.3980% |
| CRC-32 | NONE | 100,000 | 0.1210 | 100.0000% |
| CRC-32 | SINGLE | 100,000 | 0.1230 | 93.7230% |
| CRC-32 | ISOLATED | 100,000 | 0.1200 | 99.7110% |
| CRC-32 | ODD | 100,000 | 0.1220 | 99.9390% |
| CRC-32 | BURST | 100,000 | 0.1530 | 98.3910% |

### 4.2 Detection Rate Comparison (by error type)

| Scheme | Single | Isolated | Odd | Burst |
|---|---|---|---|---|
| Checksum-16 | 93.75% | 97.12% | 99.21% | 98.38% |
| CRC-8 | 93.78% | 98.89% | 99.81% | 98.10% |
| CRC-10 | 93.59% | 99.71% | 99.94% | 98.33% |
| CRC-16 | 93.64% | 99.71% | 99.94% | 98.40% |
| CRC-32 | 93.72% | 99.71% | 99.94% | 98.39% |

### 4.3 Execution Time Comparison

| Scheme | Time for 100K iterations (seconds) |
|---|---|
| Checksum-16 | 0.025 |
| CRC-8 | 0.038 |
| CRC-10 | 0.048 |
| CRC-16 | 0.048 |
| CRC-32 | 0.121 |

Checksum-16 is the fastest because it performs simple 16-bit addition, while CRC schemes require a nested loop (8 bit-shift iterations per byte). CRC-32 is the slowest because it operates on a 32-bit register.

---

## 5. Analysis

### 5.1 Discussion on Results

**Clean path (NONE):** All five schemes show 100% detection rate with no errors injected, confirming that the FCS computation and verification logic is correct — no false positives are produced.

**Isolated errors:** This is where the CRC schemes show a clear advantage over Checksum. CRC-10, CRC-16, and CRC-32 all detect ≥99.7% of isolated two-bit errors, while Checksum-16 detects only ~97.1%. This happens because two bit flips in separate bytes can cancel each other out in a simple sum (one flip adds the same value the other subtracts), but the polynomial division used by CRC does not suffer from this kind of cancellation.

**Odd errors:** All schemes perform well (≥99.2%), with CRC schemes reaching ≥99.8%. This is because three random bit flips are unlikely to produce exact cancellation in either scheme.

**Single-bit and burst errors:** All schemes show similar detection rates (~93.7%). The ~6% undetected rate occurs because our error injection applies to the entire 64-byte frame, including the 4-byte FCS field. When the error happens to land inside the FCS field itself (probability ≈ 4/64 = 6.25%), it corrupts the stored FCS rather than the data, and the recomputed FCS (computed from unchanged data) may accidentally match the corrupted stored FCS.

**Execution time:** Checksum-16 (0.028s) is roughly 4× faster than CRC-32 (0.120s) for 100K iterations. CRC-8 through CRC-16 fall in between (0.04–0.05s). The difference comes from the computational complexity: Checksum performs one addition per 16-bit word, while CRC performs 8 conditional XOR-and-shift operations per byte.

### 5.2 Known Limitations

1. **UDP is unreliable.** Frames can be dropped entirely by the network. The program does not implement any retransmission or acknowledgment mechanism.
2. **No file reassembly.** The receiver processes each frame independently and does not reconstruct the original file from the received frames.

### 5.3 Possible Improvements

- Using a **lookup table** for CRC-32 would eliminate the inner 8-iteration loop and significantly speed up the computation.
- Adding a **Flow Control** protocol on top would allow retransmission of corrupted frames.
- Supporting **variable burst lengths** in the evaluator would allow observing how detection rates change with different burst sizes.
- Logging results to **CSV** for generating graphs and plots of detection rates.

---

## 6. Comments

### What I Learned

This assignment gave practical experience with how error detection works at the data link layer. Implementing CRC from scratch — performing bitwise polynomial long division, understanding why CRC-10 needs bit-alignment within a 16-bit register, and why CRC-32 uses a reflected algorithm — was much more instructive than studying the formulas alone. Working with packed structs, network byte order (`htons`/`ntohs`), and cross-platform socket APIs (Winsock vs. POSIX) taught important lessons about writing portable network code.

### What Was Challenging

- Designing the appropriate frame structure, keeping in mind the future improvements on this project.
- Getting CRC-10 right was difficult because the 10-bit polynomial has to be left-shifted to align within a 16-bit variable, and the final result needs to be right-shifted and masked back to 10 bits.
- Ensuring the frame struct had the same binary layout on Windows and Linux required understanding compiler-specific packing directives.

