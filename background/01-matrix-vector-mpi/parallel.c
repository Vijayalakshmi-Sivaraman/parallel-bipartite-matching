#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 400
#define P 16
#define BLOCK_SIZE (N / P)

void mat_vect_mult(double A[BLOCK_SIZE][N], double x[N], double y[BLOCK_SIZE]) {
    for (int i = 0; i < BLOCK_SIZE; i++) {
        y[i] = 0.0;
        for (int j = 0; j < N; j++) {
            y[i] += A[i][j] * x[j];
        }
    }
}

int main(int argc, char *argv[]) {
    int rank, size;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != P) {
        if (rank == 0) {
            printf("Please run with %d processes.\n", P);
        }
        MPI_Finalize();
        return 1;
    }

    double (*A)[N] = malloc(BLOCK_SIZE * N * sizeof(double));
    double x[N], y[BLOCK_SIZE], y_global[N];

    if (rank == 0) {
        double A_full[N][N];
        for (int i = 0; i < N; i++) {
            x[i] = 1.0;
            for (int j = 0; j < N; j++) {
                A_full[i][j] = j + 1;
            }
        }
        MPI_Scatter(A_full, BLOCK_SIZE * N, MPI_DOUBLE, A, BLOCK_SIZE * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    } else {
        MPI_Scatter(NULL, BLOCK_SIZE * N, MPI_DOUBLE, A, BLOCK_SIZE * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }

    MPI_Bcast(x, N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Barrier(MPI_COMM_WORLD);

    double start_time = MPI_Wtime();
    mat_vect_mult(A, x, y);
    MPI_Gather(y, BLOCK_SIZE, MPI_DOUBLE, y_global, BLOCK_SIZE, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    double end_time = MPI_Wtime();

    if (rank == 0) {
        printf("Parallel Execution Completed\n");
        printf("Execution Time: %f seconds\n", end_time - start_time);
        FILE *fp = fopen("result.txt", "w");
        for (int i = 0; i < N; i++) {
            fprintf(fp, "%f\n", y_global[i]);
        }
        fclose(fp);
    }

    free(A);
    MPI_Finalize();
    return 0;
}

