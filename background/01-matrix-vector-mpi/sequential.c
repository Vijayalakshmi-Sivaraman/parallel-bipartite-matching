#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

#define N 400

void mat_vect_mult(double A[N][N], double x[N], double y[N]) {
    for (int i = 0; i < N; i++) {
        y[i] = 0.0;
        for (int j = 0; j < N; j++) {
            y[i] += A[i][j] * x[j];
        }
    }
}

double get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec * 1e-6;
}

int main() {
    double A[N][N], x[N], y[N];

    for (int i = 0; i < N; i++) {
        x[i] = 1.0;
        for (int j = 0; j < N; j++) {
            A[i][j] = j + 1;
        }
    }

    double start = get_time();
    mat_vect_mult(A, x, y);
    double end = get_time();

    printf("Sequential Execution Time: %f seconds\n", end - start);
    return 0;
}

