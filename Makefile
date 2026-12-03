CC = gcc
CFLAGS = -Wall -Wextra -g

all: dots

dots: main.c game.c board.c bot.c game.h board.h bot.h
	$(CC) $(CFLAGS) -o dots main.c game.c board.c bot.c

clean:
	rm -f dots *.o

.PHONY: all clean
