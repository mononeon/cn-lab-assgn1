# Network Error Detection & Simulation Framework

A professional, cross-platform C framework for simulating network data transmission and evaluating various error detection algorithms. This project implements a robust UDP-based network protocol to transfer data frames across devices, inject artificial bit-level errors, and validate the integrity of received payloads using advanced checksums and Cyclic Redundancy Checks (CRCs).

The architecture is explicitly designed to be extensible, establishing foundational dataframe structures capable of supporting future data link layer protocol implementations, including Flow Control (Stop-and-Wait, Sliding Window) and Media Access Control (CSMA/CD).

## Features

* **Cross-Platform Networking**: Utilizes `Winsock2` on Windows and standard POSIX `<sys/socket.h>` on Unix/Linux, ensuring seamless UDP network transmission regardless of the host operating system.
* **Extensive Error Detection Algorithms**:
  * 16-bit Checksum (1's complement addition)
  * CRC-8
  * CRC-10
  * CRC-16 (USB Standard)
  * CRC-32 (Ethernet Standard, Table-driven for extreme performance)
* **Configurable Error Injection**: Capable of dynamically injecting various error models (Single-bit, Burst, Odd, Isolated) into data frames during transit to test protocol robustness.
* **Advanced DataFrame Architecture**: Implements a strict, byte-aligned 64-byte frame structure consisting of MAC addressing, sequence numbering, control flags, payload, and a Frame Check Sequence (FCS).
* **Automated Evaluation Suite**: Includes a high-performance C-based benchmarking tool that iteratively tests millions of frames to accurately measure algorithm execution time (CPU cycles) and detection success rates.

## Project Structure

```text
error-detection/
├── bin/                    # Compiled executables and object files
├── include/                # Header files (.h)
│   ├── checksum.h          # Checksum16 definitions
│   ├── constants.h         # System-wide configuration constants
│   ├── crc.h               # CRC definitions (8/10/16/32)
│   ├── error_inject.h      # Error injection logic definitions
│   └── frame.h             # DataFrame and FrameHeader architecture
├── src/                    # Source files (.c)
│   ├── checksum.c          # Checksum logic implementation
│   ├── crc.c               # CRC logic implementation
│   ├── error_inject.c      # Bitwise error corruption algorithms
│   ├── evaluate.c          # Performance evaluation binary
│   ├── receiver.c          # UDP Network receiver application
│   └── sender.c            # UDP Network sender application
└── Makefile                # Cross-platform build automation
```

## Protocol Architecture

The framework relies on a heavily optimized, fixed-size 64-byte `DataFrame`. Memory packing pragmas ensure exact alignment across differing compiler ABIs.

### FrameHeader (16 Bytes)
* `src_mac` (6 bytes): Source hardware address.
* `dest_mac` (6 bytes): Destination hardware address.
* `length` (2 bytes): Size of the valid payload.
* `seq_num` (1 byte): Sequential identifier for Flow Control.
* `flags` (1 byte): Control identifiers (Data, ACK, NAK, etc.).

### DataFrame (64 Bytes)
* `header` (16 bytes): The `FrameHeader`.
* `payload` (44 bytes): Raw data chunk.
* `fcs` (4 bytes): Frame Check Sequence (Checksum or CRC output).

## Build Instructions

The project uses a standard Makefile. It automatically detects Windows environments to link the required Winsock libraries.

### Linux / Unix / macOS
```bash
make clean
make
```

### Windows (MSYS2 / MinGW)
Use your environment's specific make command (e.g., `mingw32-make` or `make`):
```bash
mingw32-make clean
mingw32-make
```

## Usage Guide

The build process produces three separate executables in the `bin/` directory. 

### 1. The Receiver (Server)
The receiver listens for incoming UDP frames on a specified port, extracts the payload, recalculates the FCS, and validates the integrity.

**Syntax:**
```bash
./bin/receiver [OPTIONS]
```
* `-p <port>`: Port to listen on (Default: `8080`).
* `-s <scheme>`: `CHECKSUM16`, `CRC8`, `CRC10`, `CRC16`, `CRC32` (Default: `CHECKSUM16`).
* `-h`: Show help page.

**Example:**
```bash
./bin/receiver -s CRC32 -p 8080
```

### 2. The Sender (Client)
The sender reads an input file, fragments it into 44-byte payloads, computes the FCS based on the selected scheme, optionally injects an error, and transmits it over the network.

**Syntax:**
```bash
./bin/sender -f <input_file> [OPTIONS]
```
* `-f <input_file>`: Path to the file you want to transmit (Required).
* `-d <dest_ip>`: The IP address of the receiver (Default: `127.0.0.1`).
* `-p <port>`: Port to send to (Default: `8080`).
* `-s <scheme>`: `CHECKSUM16`, `CRC8`, `CRC10`, `CRC16`, `CRC32` (Default: `CHECKSUM16`).
* `-e <error_type>`: `NONE`, `SINGLE`, `ISOLATED`, `ODD`, `BURST` (Default: `NONE`).
* `-h`: Show help page.

**Example:**
```bash
./bin/sender -f data.txt -d 127.0.0.1 -s CRC32 -e SINGLE -p 8080
```

### 3. The Evaluator (Benchmarking)
A standalone benchmarking tool that evaluates the performance and mathematical reliability of all error detection schemes natively in C. It performs millions of iterations to measure CPU execution time and detection success rates.

**Syntax:**
```bash
./bin/evaluate [OPTIONS]
```
* `-n <number>`: Number of iterations per scheme and error type (Default: `1000000`).
* `-h`: Show help page.

**Example:**
```bash
./bin/evaluate -n 500000
```

**Sample Output:**
```text
=========================================================================
                ERROR DETECTION SCHEME EVALUATION                        
=========================================================================
| Scheme       | Error Type | Iterations    | Time Taken (s)  | Detection Rate |
|--------------|------------|---------------|-----------------|----------------|
| CHECKSUM16   | NONE       |       1000000 |          0.2790 |      100.0000% |
| CHECKSUM16   | SINGLE     |       1000000 |          0.2780 |      100.0000% |
| CHECKSUM16   | ISOLATED   |       1000000 |          0.2860 |       96.9659% |
| CHECKSUM16   | ODD        |       1000000 |          0.2970 |       99.7125% |
| CHECKSUM16   | BURST      |       1000000 |          0.2750 |       99.9986% |
| CRC8         | NONE       |       1000000 |          0.3800 |      100.0000% |
| CRC8         | SINGLE     |       1000000 |          0.4180 |      100.0000% |
| CRC8         | ISOLATED   |       1000000 |          0.4240 |       99.1884% |
| CRC8         | ODD        |       1000000 |          0.5280 |      100.0000% |
| CRC8         | BURST      |       1000000 |          0.5450 |      100.0000% |
| CRC32        | BURST      |       1000000 |          0.4620 |      100.0000% |
...
=========================================================================
```
