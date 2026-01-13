CC = gcc
CFLAGS = -std=c11 -g -Wall -Wno-unused-variable -Wno-unused-function

# Source files
SRCS = analyzer.c database.c execute.c main.c parser.c resultset.c scanner.c tokenqueue.c util.c

# Object files
OBJS = $(SRCS:.c=.o)

# Target executable
TARGET = sql_parser

# Default target
all: $(TARGET)

# Build the executable
build: $(TARGET)

# Link object files into executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Compile source files to object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

# Run the program with CTA database
run: $(TARGET)
	./$(TARGET) CTA

# Windows targets
build-win:
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET).exe

run-win: build-win
	$(TARGET).exe CTA

.PHONY: all build clean run build-win run-win
