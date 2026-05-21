#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

#define N 2048
#define BLOCK_SIZE 256

int main(int argc, char *argv[]) {
    int rank, size;
    int A[N][N], B[N][N], C_parallel[N][N];
    int local_A[BLOCK_SIZE][N], local_B[BLOCK_SIZE][N], local_C[BLOCK_SIZE][N];
    struct timeval start_seq, end_seq, start_parallel, end_parallel;
    double time_seq, time_parallel;
    FILE *fp;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (rank == 0) {
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                A[i][j] = B[i][j] = j + 1;

        fp = fopen("result.txt", "w");
        if (fp == NULL) {
            perror("Error opening result.txt");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        fprintf(fp, "Input Matrix A:\n");
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++)
                fprintf(fp, "%d ", A[i][j]);
            fprintf(fp, "\n");
        }
        fprintf(fp, "\nInput Matrix B:\n");
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++)
                fprintf(fp, "%d ", B[i][j]);
            fprintf(fp, "\n");
        }
        fclose(fp);

        int C_sequential[N][N];
        gettimeofday(&start_seq, NULL);
        for (int i = 0; i < N; i++)
            for (int j = 0; j < N; j++)
                C_sequential[i][j] = A[i][j] + B[i][j];
        gettimeofday(&end_seq, NULL);
        time_seq = (end_seq.tv_sec - start_seq.tv_sec) + (end_seq.tv_usec - start_seq.tv_usec) / 1000000.0;

        fp = fopen("result.txt", "a");
        if (fp == NULL) {
            perror("Error opening result.txt");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        fprintf(fp, "\nSequential Result:\n");
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++)
                fprintf(fp, "%d ", C_sequential[i][j]);
            fprintf(fp, "\n");
        }
        fprintf(fp, "\nSequential Time: %f seconds\n\n", time_seq);
        fclose(fp);
    }

    MPI_Barrier(MPI_COMM_WORLD);

    if (size != 8) {
        if (rank == 0)
            fprintf(stderr, "This program requires exactly 8 processes.\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0)
        gettimeofday(&start_parallel, NULL);

    MPI_Scatter(A, BLOCK_SIZE * N, MPI_INT, local_A, BLOCK_SIZE * N, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatter(B, BLOCK_SIZE * N, MPI_INT, local_B, BLOCK_SIZE * N, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < BLOCK_SIZE; i++)
        for (int j = 0; j < N; j++)
            local_C[i][j] = local_A[i][j] + local_B[i][j];

    printf("Process %d: Done\n", rank);

    MPI_Gather(local_C, BLOCK_SIZE * N, MPI_INT, C_parallel, BLOCK_SIZE * N, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        gettimeofday(&end_parallel, NULL);
        time_parallel = (end_parallel.tv_sec - start_parallel.tv_sec) + (end_parallel.tv_usec - start_parallel.tv_usec) / 1000000.0;

        fp = fopen("result.txt", "a");
        if (fp == NULL) {
            perror("Error opening result.txt");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        fprintf(fp, "\nParallel Result:\n");
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++)
                fprintf(fp, "%d ", C_parallel[i][j]);
            fprintf(fp, "\n");
        }
        fprintf(fp, "\nParallel Time: %f seconds\n", time_parallel);
        fclose(fp);

        printf("Sequential Time: %f seconds\n", time_seq);
        printf("Parallel Time: %f seconds\n", time_parallel);
        printf("Speedup: %f\n", time_seq / time_parallel);
    }

    MPI_Finalize();
    return 0;
}

