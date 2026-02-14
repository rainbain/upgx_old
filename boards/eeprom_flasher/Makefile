CC      := gcc
TARGET  := ft232h_flash
SRC     := ft232h_flash.c

# Try pkg-config first
PKG_CONFIG := $(shell which pkg-config 2>/dev/null)

ifeq ($(PKG_CONFIG),)
    CFLAGS  := -O2 -Wall
    LDFLAGS := -lftdi1
else
    CFLAGS  := -O2 -Wall $(shell pkg-config --cflags libftdi1)
    LDFLAGS := $(shell pkg-config --libs libftdi1)
endif

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
