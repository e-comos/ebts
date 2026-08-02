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
ECLIB_LIB ?= /usr/local/lib/libeclib.a
SRCDIR = src
OBJDIR = build
TARGET = ebts
BIN_TARGET = ebts.bin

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

OBJECTS     = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
BIN_OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(OBJDIR)/ecomos/%.o)

.PHONY: all clean debug run bin

all: $(TARGET) $(BIN_TARGET)

# --- Dev build (Linux host, standard libc) ---
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# --- Flat binary build from the host executable ---
bin: $(BIN_TARGET)

$(BIN_TARGET): $(TARGET)
	objcopy -O binary $(TARGET) $(BIN_TARGET)

debug: CFLAGS += -DDEBUG -O0
debug: $(TARGET)

clean:
	rm -rf $(OBJDIR) $(TARGET) $(BIN_TARGET)

run: $(TARGET)
	./$(TARGET)