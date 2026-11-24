
# the compiler to use
CC = gcc

# compiler flags:
# -Wall  turns on common compiler warnings
# -Wextra enables additional warnings
# -std=c11 uses the C11 standard
# -Iinclude searches for header files in the include directory
CFLAGS = -Wall -Wextra -std=c11 -Iinclude

# libraries to link
LFLAGS = -LC:/msys64/ucrt64/lib -lgnurx

# source files
SOURCES = src/main.c src/source.c src/token.c src/lexer.c src/lexer_regex.c

# executable file
TARGET = compiler.exe

# default target
all: $(TARGET)

# compile and link source files
$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(LFLAGS)

# remove generated executable
clean:
	del /Q $(TARGET) 2>NUL
.PHONY: all clean

