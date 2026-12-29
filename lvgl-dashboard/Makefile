# Mini210s LVGL 9.2 Dashboard Makefile
#
# Usage:
#   make fetch-lvgl   -> Shallow-clone official LVGL v9.2.2 into ./lvgl (once)
#   make              -> Build mini210s-lvgl-fbdev (/dev/fb0 + Goodix GT801 evdev)
#   make clean

CC       ?= gcc
LVGL_DIR ?= lvgl
LVGL_TAG ?= v9.2.2

CFLAGS   := -O2 -Wall -Wextra -std=gnu11 -DLV_CONF_INCLUDE_SIMPLE -I. -I$(LVGL_DIR)
LDFLAGS  := -lm -lpthread

APP_SRCS := main.c \
            ../common/mini210s_hw.c \
            ../common/weather_client.c \
            widgets/lv_mini_widgets.c \
            screens/lv_screen_lab.c \
            screens/lv_screen_auto.c \
            screens/lv_screen_weather.c

LVGL_SRCS := $(shell test -d $(LVGL_DIR)/src && find $(LVGL_DIR)/src -name '*.c')
OBJS      := $(APP_SRCS:.c=.o) $(LVGL_SRCS:.c=.o)

TARGET := mini210s-lvgl-fbdev

.PHONY: all fetch-lvgl clean

all: check-lvgl $(TARGET)

check-lvgl:
	@if [ ! -d "$(LVGL_DIR)/src" ]; then \
		echo "LVGL sources not found in ./$(LVGL_DIR). Run 'make fetch-lvgl' first."; \
		exit 1; \
	fi

fetch-lvgl:
	@if [ ! -d "$(LVGL_DIR)/src" ]; then \
		git clone --depth 1 --branch $(LVGL_TAG) https://github.com/lvgl/lvgl.git $(LVGL_DIR); \
	else \
		echo "LVGL already present in ./$(LVGL_DIR)"; \
	fi

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(APP_SRCS:.c=.o)
	@if [ -d "$(LVGL_DIR)/src" ]; then find $(LVGL_DIR)/src -name '*.o' -delete; fi
