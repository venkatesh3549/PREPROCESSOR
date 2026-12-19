CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = mypreprocessor
SOURCES = file_inclusion.c comment_removal.c macro_handler.c
OBJECTS = $(SOURCES:.c=.o)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)

%.o: %.c preprocessor.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET) *.i

.PHONY: clean
