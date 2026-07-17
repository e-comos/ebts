# *
# * This program is free software: you can redistribute it and/or modify
# * it under the terms of the GNU Affero General Public License as published
# * by the Free Software Foundation, either version 3 of the License, or
# * (at your option) any later version.
# *
# * This program is distributed in the hope that it will be useful,
# * but WITHOUT ANY WARRANTY; without even the implied warranty of
# * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# * GNU Affero General Public License for more details.
# *
# * You should have received a copy of the GNU Affero General Public License
# * along with this program.  If not, see <https://www.gnu.org/licenses/>.

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -Iinclude/
ECLIB_DIR    = ../ECLib
ECLIB_LIB    = $(ECLIB_DIR)/lib/libeclib_baremetal.a

ECOMOS_CFLAGS = -m32 -ffreestanding -nostdlib -fno-builtin -fno-stack-protector \
                -std=c99 -O2 -Isrc/ -I$(ECLIB_DIR)/include -DECOMOS_BUILD \
                -include src/compat.h
ECOMOS_LDFLAGS = -m elf_i386 -T ebts.ld --oformat binary
SRCDIR = src
OBJDIR = build
TARGET = ebts
BIN_TARGET = ebts.bin

SOURCES = $(SRCDIR)/main.c \
          $(SRCDIR)/shell/shell.c \
          $(SRCDIR)/shell/command.c \
          $(SRCDIR)/shell/object.c \
          $(SRCDIR)/shell/user.c \
          $(SRCDIR)/shell/commandbox.c \
          $(SRCDIR)/shell/console.c \
          $(SRCDIR)/utils/memory.c \
          $(SRCDIR)/utils/string.c \
          $(SRCDIR)/utils/heap.c \
          $(SRCDIR)/shell/prompt.c

OBJECTS     = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
BIN_OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/ecomos/%.o)

.PHONY: all clean debug run bin

all: $(TARGET)

# --- Dev build (Linux host, standard libc) ---
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# --- Flat binary build (E-comOS target) ---
bin: $(ECLIB_LIB) $(BIN_TARGET)

$(ECLIB_LIB):
	$(MAKE) -C $(ECLIB_DIR) -f Makefile.baremetal baremetal

$(BIN_TARGET): $(BIN_OBJECTS)
	ld $(ECOMOS_LDFLAGS) -o $(BIN_TARGET) $(BIN_OBJECTS) $(ECLIB_LIB)

$(OBJDIR)/ecomos/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(ECOMOS_CFLAGS) -c $< -o $@

debug: CFLAGS += -DDEBUG -O0
debug: $(TARGET)

clean:
	rm -rf $(OBJDIR) $(TARGET) $(BIN_TARGET)

run: $(TARGET)
	./$(TARGET)