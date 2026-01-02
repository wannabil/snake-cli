CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = snake
SOURCE = snake.c

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE)

clean:
	rm -f $(TARGET)

.PHONY: clean

