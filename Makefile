CC      := gcc
STD     := -std=c17
WARN    := -Wall -Wextra -Werror
CPPFLAGS ?=

SRCS    := $(wildcard *.c)
TARGET  := app

BUILD_DIR := build
DBG_DIR   := $(BUILD_DIR)/debug
REL_DIR   := $(BUILD_DIR)/release
SAN_DIR   := $(BUILD_DIR)/san

DBG_FLAGS := -g -O0
REL_FLAGS := -O2 -DNDEBUG
SAN_FLAGS := -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

DBG_OBJS  := $(patsubst %.c,$(DBG_DIR)/%.o,$(SRCS))
REL_OBJS  := $(patsubst %.c,$(REL_DIR)/%.o,$(SRCS))
SAN_OBJS  := $(patsubst %.c,$(SAN_DIR)/%.o,$(SRCS))

.PHONY: all debug release san run-san clean

all: debug

debug: $(DBG_DIR)/$(TARGET)
release: $(REL_DIR)/$(TARGET)
san: $(SAN_DIR)/$(TARGET)

$(DBG_DIR)/%.o: %.c | $(DBG_DIR)
	$(CC) $(CPPFLAGS) $(STD) $(WARN) $(DBG_FLAGS) -MMD -MP -c $< -o $@

$(REL_DIR)/%.o: %.c | $(REL_DIR)
	$(CC) $(CPPFLAGS) $(STD) $(WARN) $(REL_FLAGS) -MMD -MP -c $< -o $@

$(SAN_DIR)/%.o: %.c | $(SAN_DIR)
	$(CC) $(CPPFLAGS) $(STD) $(WARN) $(SAN_FLAGS) -MMD -MP -c $< -o $@

$(DBG_DIR)/$(TARGET): $(DBG_OBJS)
	$(CC) $(DBG_FLAGS) $^ -o $@

$(REL_DIR)/$(TARGET): $(REL_OBJS)
	$(CC) $(REL_FLAGS) $^ -o $@

$(SAN_DIR)/$(TARGET): $(SAN_OBJS)
	$(CC) $(SAN_FLAGS) $^ -o $@

run-san: san
	./$(SAN_DIR)/$(TARGET)

$(DBG_DIR) $(REL_DIR) $(SAN_DIR):
	mkdir -p $@

-include $(wildcard $(DBG_DIR)/*.d $(REL_DIR)/*.d $(SAN_DIR)/*.d)

clean:
	rm -rf $(BUILD_DIR)