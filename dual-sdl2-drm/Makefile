# Mini210s Dual-Display SDL2 + DRM/KMS Example Makefile
CC      ?= gcc
CFLAGS  := -O2 -Wall -Wextra -std=gnu11 $(shell pkg-config --cflags sdl2 libdrm)
LDFLAGS := $(shell pkg-config --libs sdl2 libdrm) -lm
TARGET  := mini210s-dual-sdl2

.PHONY: all clean

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

clean:
	rm -f $(TARGET)