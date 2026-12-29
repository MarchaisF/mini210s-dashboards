# Mini210s Cairo 2D Dashboard Makefile
#
# Usage:
#   make                  -> Build for Mini210s (/dev/fb0 + Goodix GT801 evdev)
#   make BACKEND=sdl2     -> Build for PC desktop preview (SDL2 window + mouse)
#   make clean

BACKEND ?= fbdev
CC      ?= gcc
CFLAGS  := -O2 -Wall -Wextra -std=gnu11 $(shell pkg-config --cflags cairo)
LDFLAGS := $(shell pkg-config --libs cairo) -lm

COMMON_SRCS := ../common/mini210s_hw.c ../common/weather_client.c
WIDGET_SRCS := widgets/ui_gauge.c widgets/ui_scope.c widgets/ui_digit.c \
               widgets/ui_bargraph.c widgets/ui_switch.c widgets/ui_slider.c \
               widgets/ui_led.c widgets/ui_weather.c
SCREEN_SRCS := screens/screen_lab.c screens/screen_auto.c screens/screen_weather.c

ifeq ($(BACKEND),sdl2)
  BACKEND_SRC := backend/display_sdl2.c
  CFLAGS      += $(shell pkg-config --cflags sdl2)
  LDFLAGS     += $(shell pkg-config --libs sdl2)
  TARGET      := mini210s-cairo-sdl2
else
  BACKEND_SRC := backend/display_fbdev.c
  TARGET      := mini210s-cairo-fbdev
endif

SRCS := main.c $(BACKEND_SRC) $(COMMON_SRCS) $(WIDGET_SRCS) $(SCREEN_SRCS)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDFLAGS)

clean:
	rm -f mini210s-cairo-fbdev mini210s-cairo-sdl2
