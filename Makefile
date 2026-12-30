CC = clang
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
TARGET = shabc
SRC = $(wildcard src/*.c)
PREFIX ?= /data/data/com.termux/files/usr
BINDIR = $(PREFIX)/bin

.PHONY: all clean install

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $(SRC)

install: $(TARGET)
	install -Dm755 $(TARGET) "$(DESTDIR)$(BINDIR)/$(TARGET)"

clean:
	rm -f $(TARGET)
