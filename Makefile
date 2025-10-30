CC = gcc
CFLAGS = -g -Wall
SRC = main.c cms.c
TARGET = cms.exe

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: all
	@echo "Running $(TARGET)..."
	@./$(TARGET)

clean:
	-rm -f $(TARGET)

test: all
	powershell -ExecutionPolicy Bypass -File test_runner.ps1
