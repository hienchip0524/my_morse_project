CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = my_morse
SRC = main.c

all:
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET) encoded.txt decoded.txt my_morse.log