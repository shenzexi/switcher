CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
LDFLAGS = -pthread -lcjson -lssl -lcrypto

TARGET = switcher
SRCS = main.c logger.c config.c core.c crypto.c protocol_http.c protocol_tls.c routing.c traffic_log.c
OBJS = $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

main.o: main.c logger.h config.h core.h crypto.h
logger.o: logger.c logger.h
config.o: config.c config.h logger.h protocol_http.h protocol_tls.h routing.h traffic_log.h
core.o: core.c core.h config.h logger.h traffic_log.h routing.h
crypto.o: crypto.c crypto.h logger.h
protocol_http.o: protocol_http.c protocol_http.h logger.h
protocol_tls.o: protocol_tls.c protocol_tls.h logger.h
routing.o: routing.c routing.h logger.h
traffic_log.o: traffic_log.c traffic_log.h logger.h
