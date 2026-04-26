# Problem 6: 3D Cartesian with 2D Sub-Communicators
# Course: MPI Parallel Computing, Paris-Saclay / IJCLab

CC       = mpicc
CFLAGS   = -O2 -Wall -std=c99
LDFLAGS  = -lm
NP       ?= 8

TARGET   = cartesian3d
SRC      = cartesian3d.c

.PHONY: all clean run run8 run27

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

run: $(TARGET)
	mpirun --oversubscribe -np $(NP) ./$(TARGET)

# Convenience targets for common perfect cube process counts
run8: $(TARGET)
	mpirun --oversubscribe -np 8 ./$(TARGET)

run27: $(TARGET)
	mpirun --oversubscribe -np 27 ./$(TARGET)

clean:
	rm -f $(TARGET)
