# Makefile - Problem 1: Ring Algorithm
# make          Build
# make run      Run with NP=4, FINAL=1020
# make run NP=8 FINAL=1050   Custom run
# make clean

CC       = mpicc
CFLAGS   = -O2 -Wall -std=c99

NP       ?= 4
FINAL    ?= 1020
MPIRUN   = mpirun --oversubscribe

TARGET   = ring
SRC      = ring.c

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

run: $(TARGET)
	$(MPIRUN) -np $(NP) ./$(TARGET) $(FINAL)

clean:
	rm -f $(TARGET)
