CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
TARGET = smart_bank

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) -o $(TARGET) main.c

clean:
	rm -f $(TARGET) customers.dat transactions.dat atm.dat

.PHONY: all clean
