CC        := gcc
SRC_DIR   ?= Q13p3
BUILD_DIR := build/debug
TARGET    := $(BUILD_DIR)/Q13p3

SRCS      := $(shell find $(SRC_DIR) -type f -name '*.c' 2>/dev/null | sort)
ifeq ($(strip $(SRCS)),)
$(error Inga .c-filer hittades i SRC_DIR='$(SRC_DIR)'. Ange t.ex. 'make SRC_DIR=Q13' eller flytta filerna)
endif

INC_DIRS  := $(shell find $(SRC_DIR) -type d 2>/dev/null)
OBJS      := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
DEPS      := $(OBJS:.o=.d)

CFLAGS    := -std=c17 -Wall -Wextra -Werror -g -O0 -MMD -MP $(addprefix -I,$(INC_DIRS))
LDFLAGS   :=

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

clean:
	rm -rf build