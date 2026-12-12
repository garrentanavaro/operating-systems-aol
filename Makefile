CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -O2
SRC     = src/main.c src/process.c src/queue.c src/scheduler.c src/quantum.c src/display.c src/metrics.c
TARGET  = simulator.exe

$(TARGET): $(SRC) src/*.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: run clean
