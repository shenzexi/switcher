CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
LDFLAGS = -pthread -lcjson

TARGET = switcher
SRCS = main.c logger.c config.c core.c
OBJS = $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

main.o: main.c logger.h config.h core.h
logger.o: logger.c logger.h
config.o: config.c config.h logger.h
core.o: core.c core.h config.h logger.h
