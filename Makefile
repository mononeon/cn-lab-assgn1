CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -O2
LDFLAGS =

# Platform specific settings
ifeq ($(OS),Windows_NT)
	LDFLAGS += -lws2_32
endif

SRC_DIR = src
BIN_DIR = bin

# Define object files
OBJS = $(BIN_DIR)/checksum.o $(BIN_DIR)/crc.o $(BIN_DIR)/error_inject.o

all: directories sender receiver evaluate

directories:
ifeq ($(OS),Windows_NT)
	@if not exist $(BIN_DIR) mkdir $(BIN_DIR)
else
	@mkdir -p $(BIN_DIR)
endif

# Compile shared logic
$(BIN_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Compile main executables
sender: $(SRC_DIR)/sender.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $(BIN_DIR)/$@ $(LDFLAGS)

receiver: $(SRC_DIR)/receiver.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $(BIN_DIR)/$@ $(LDFLAGS)

evaluate: $(SRC_DIR)/evaluate.c $(OBJS)
	$(CC) $(CFLAGS) $^ -o $(BIN_DIR)/$@ $(LDFLAGS)

clean:
ifeq ($(OS),Windows_NT)
	@if exist $(BIN_DIR) rmdir /s /q $(BIN_DIR)
else
	rm -rf $(BIN_DIR)
endif