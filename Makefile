CC      := gcc
WINDRES := windres

CFLAGS  := -std=c11 -Wall -Wextra -Werror -O2 -DUNICODE -D_UNICODE -Isrc
LDFLAGS := -municode -mwindows -s
LIBS    := -lwtsapi32 -lshell32 -luser32 -ladvapi32

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/KeepScreen.exe

SRCS := src/main.c src/keepalive.c src/autostart.c src/tray.c src/status_wnd.c
OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRCS))
RES  := $(BUILD_DIR)/app.res

.PHONY: all clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(RES): res/app.rc res/KeepScreen.ico res/app.manifest src/resource.h | $(BUILD_DIR)
	$(WINDRES) $< -O coff -o $@

$(TARGET): $(OBJS) $(RES)
	$(CC) $(OBJS) $(RES) $(LDFLAGS) $(LIBS) -o $@

clean:
	rm -rf $(BUILD_DIR)
