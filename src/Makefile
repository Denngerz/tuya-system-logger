CC = gcc
CFLAGS = -g -Wall -Wextra
CPPFLAGS = -I../include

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