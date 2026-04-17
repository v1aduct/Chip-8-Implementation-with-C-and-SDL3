CC = gcc
CFLAGS = -I"C:/msys64/ucrt64/include" -Wall -Wextra
LDFLAGS = -L"C:/msys64/ucrt64/lib" -lSDL3
TARGET = chip8.exe
SRC = chip8.c main.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(SRC) -o $(TARGET) $(CFLAGS) $(LDFLAGS)

clean:
	del $(TARGET)

run: all
	./$(TARGET)