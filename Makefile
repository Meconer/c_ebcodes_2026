CC        := gcc
CFLAGS    := -std=c17 -Wall -Wextra -Werror -g -O0 -MMD -MP
BUILD_DIR := build/debug
TARGET    := $(BUILD_DIR)/Q13p3
OBJS      := $(BUILD_DIR)/Q13p3.o $(BUILD_DIR)/hashset.o
DEPS      := $(OBJS:.o=.d)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -rf build