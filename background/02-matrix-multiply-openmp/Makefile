CC = gcc

CFLAGS = -fopenmp

EXE = hw4

SRC = hw4.c

all: $(EXE)

$(EXE): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(EXE)

run: $(EXE)
	bash run_exp.sh

clean:
	rm -f $(EXE) output.txt result.txt

