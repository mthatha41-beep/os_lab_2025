CC = gcc
CFLAGS = -Wall -Wextra -g -pthread
TARGETS = server client


all: $(TARGETS)


server: server.c math_lib.c
	$(CC) $(CFLAGS) -o $@ $^


client: client.c math_lib.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(TARGETS)