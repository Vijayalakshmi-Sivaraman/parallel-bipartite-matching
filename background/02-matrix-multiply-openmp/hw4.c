#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

#define MATRIX_SIZE 2048

void initialize_matrices(int A[MATRIX_SIZE][MATRIX_SIZE], int B[MATRIX_SIZE][MATRIX_SIZE]) {
    int i, j;
    #pragma omp parallel for private(i, j) schedule(static)
    for (i = 0; i < MATRIX_SIZE; i++) {
        for (j = 0; j < MATRIX_SIZE; j++) {
            A[i][j] = 1;
            B[i][j] = 2;
        }
    }
}

void multiply_matrices(int A[MATRIX_SIZE][MATRIX_SIZE], int B[MATRIX_SIZE][MATRIX_SIZE], int C[MATRIX_SIZE][MATRIX_SIZE]) {
    int i, j, k;
    #pragma omp parallel for private(i, j, k) shared(A, B, C) schedule(runtime)
    for (i = 0; i < MATRIX_SIZE; i++) {
        for (j = 0; j < MATRIX_SIZE; j++) {
            int sum = 0;
            for (k = 0; k < MATRIX_SIZE; k++) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
}

int main() {
    int A[MATRIX_SIZE][MATRIX_SIZE], B[MATRIX_SIZE][MATRIX_SIZE], C[MATRIX_SIZE][MATRIX_SIZE];
    initialize_matrices(A, B);

    int thread_counts[] = {1, 2, 4, 8, 16, 32};
    for (int i = 0; i < 6; i++) {
        int threads = thread_counts[i];
        omp_set_num_threads(threads);

        double start_time = omp_get_wtime();
        multiply_matrices(A, B, C);
        double end_time = omp_get_wtime();

        printf("Threads: %d, Execution time: %f seconds\n", threads, end_time - start_time);
    }

    return 0;
}

