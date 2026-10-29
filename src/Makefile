CC = gcc
CFLAGS   = -g -Wall -Wextra
ROOT_DIR = $(abspath ..)
SDK_DIR  = $(ROOT_DIR)/lib/tuya-iot-core-sdk
SDK_LIB  = $(SDK_DIR)/build/lib
SDK_SO   = $(SDK_LIB)/liblink_core.so
CPPFLAGS = -I../include -I$(SDK_DIR)/include -I$(SDK_DIR)/interface -I$(SDK_DIR)/utils
LDFLAGS  = -L$(SDK_LIB) -Wl,-rpath,'$$ORIGIN/../lib/tuya-iot-core-sdk/build/lib'
LDLIBS   = -llink_core -lmiddleware_implementation -lplatform_port -lutils_modules

SRCS = $(wildcard *.c)
OBJS = $(patsubst %.c,../build/%.o,$(SRCS))
EX = ../bin/system_logger

.PHONY: all clean system_logger sdk-clean

all: system_logger

system_logger: $(EX)

$(EX): $(OBJS) $(SDK_SO)
		mkdir -p $(@D)
		$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

$(OBJS): ../build/%.o: %.c
		mkdir -p $(@D)
		$(CC) -c $(CFLAGS) $(CPPFLAGS) $< -o $@

clean:
		$(RM) $(EX) $(OBJS)