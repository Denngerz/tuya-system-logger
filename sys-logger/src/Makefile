BIN:=sys-logger
LDLIBS+=-llink_core -lmiddleware_implementation -lplatform_port -lutils_modules -lubus -lubox -lblobmsg_json -largp
CFLAGS += -Wall -Wextra
CPPFLAGS+=-I$(CURDIR)
SRC:=$(wildcard *.c)
OBJS:=$(SRC:.c=.o)
	
.PHONY: all clean

all: $(BIN)

$(BIN): $(OBJS)	
	$(CC) $(LDFLAGS) -o $@ $(CFLAGS) $^ $(LDLIBS)

clean:
	rm -f $(BIN) $(OBJS)
