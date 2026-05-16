CC = gcc
CFLAGS = -Wall -Wextra

all:
	$(CC) $(CFLAGS) uart_comm.c -o uart_comm

clean:
	rm -f uart_comm
