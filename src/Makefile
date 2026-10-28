CC = gcc
SDK_DIR  = $(HOME)/internship/tuya-iot-core-sdk
CPPFLAGS = -I../include -I$(SDK_DIR)/include -I$(SDK_DIR)/interface -I$(SDK_DIR)/utils
LDFLAGS  = -L$(SDK_DIR)/build/lib -Wl,-rpath,$(SDK_DIR)/build/lib
LDLIBS   = -llink_core -lmiddleware_implementation -lplatform_port -lutils_modules

SRCS = $(wildcard *.c)
OBJS = $(patsubst %.c,../build/%.o,$(SRCS))
EX = ../bin/system_logger

.PHONY: all clean system_logger

all: system_logger

system_logger: $(EX)

$(EX): $(OBJS)
		mkdir -p $(@D)
		$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(OBJS): ../build/%.o: %.c
		mkdir -p $(@D)
		$(CC) -c $(CFLAGS) $(CPPFLAGS) $< -o $@

clean:
		$(RM) $(EX) $(OBJS)