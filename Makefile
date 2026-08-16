CC      = x86_64-elf-gcc
AS      = x86_64-elf-as

# User-local prefix pointing to where eclib was installed
PREFIX  ?= $(HOME)/.local/eclib

CFLAGS  = -Wall -Wextra -std=c99 -g -Iinclude/ -I$(PREFIX)/include -ffreestanding -nostdlib -static -fno-pie -no-pie -mno-red-zone
LDFLAGS = -L$(PREFIX)/lib -nostdlib -static -no-pie -Wl,-Map=service.map -T ebts.ld
LDLIBS  = -leclib

SRCDIR = src
OBJDIR = build
TARGET = ebts
BIN_TARGET = ebts.bin

# Separate startup assembly from standard C sources
START_SRC = $(SRCDIR)/start.S
START_OBJ = $(OBJDIR)/start.o

SOURCES = $(SRCDIR)/main.c \
          $(SRCDIR)/shell/shell.c \
          $(SRCDIR)/shell/command.c \
          $(SRCDIR)/shell/user.c \
          $(SRCDIR)/shell/commandbox.c \
          $(SRCDIR)/shell/console.c \
          $(SRCDIR)/utils/memory.c \
          $(SRCDIR)/utils/string.c \
          $(SRCDIR)/utils/heap.c \
          $(SRCDIR)/shell/prompt.c

OBJECTS = $(START_OBJ) $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

.PHONY: all clean debug bin run

all: $(TARGET) $(BIN_TARGET)

# --- Dev build ---
$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $(TARGET) $(LDLIBS)

# Rule for compiling C files
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Rule for assembling start.S
$(START_OBJ): $(START_SRC)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# --- Flat binary build using cross-objcopy ---
bin: $(BIN_TARGET)

$(BIN_TARGET): $(TARGET)
	x86_64-elf-objcopy -O binary $(TARGET) $(BIN_TARGET)

debug: CFLAGS += -DDEBUG -O0
debug: $(TARGET)

clean:
	rm -rf $(OBJDIR) $(TARGET) $(BIN_TARGET)

run: $(TARGET)
	@echo "Error: Cannot execute bare-metal ELF binaries directly on macOS host."
	@echo "Use QEMU or your microkernel loader to run $(BIN_TARGET)."
