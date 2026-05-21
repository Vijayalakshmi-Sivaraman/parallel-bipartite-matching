all: karp_sipser_mpi run

karp_sipser_mpi: karp_sipser_mpi.c
	mpicc -O3 -Wall karp_sipser_mpi.c -o karp_sipser_mpi

run:
	script -q -c "mpirun -np 16 ./karp_sipser_mpi" tmp.txt
	grep -v 'Script started' tmp.txt > output.txt
	rm -f tmp.txt typescript

clean:
	rm -f karp_sipser_mpi output.txt tmp.txt typescript

