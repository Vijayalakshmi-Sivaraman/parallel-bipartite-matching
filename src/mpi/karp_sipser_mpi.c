#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define MAX_VERTICES 2000
#define SPARSITY 0.0003
#define MAX_SUPERSTEPS 100
#define NUM_GRAPHS 5

typedef struct { int u, v, matched; } Edge;

Edge *local_edges;
int num_local_edges;
int num_vertices_per_proc;
int matched[MAX_VERTICES];
int row_degree[MAX_VERTICES];

int rank, size;
double comm_time;

void optimized_partition_and_generate(int graph_id) {
    int start_u = rank * num_vertices_per_proc;
    int end_u = start_u + num_vertices_per_proc;
    int max_edges = num_vertices_per_proc * MAX_VERTICES * SPARSITY * 2;

    local_edges = malloc(max_edges * sizeof(Edge));
    num_local_edges = 0;

    for (int i = 0; i < MAX_VERTICES; i++) {
        matched[i] = -1;
        row_degree[i] = 0;
    }

    srand(42 + rank + graph_id * 17); // Unique seed per graph

    for (int u = start_u; u < end_u; u++) {
        for (int v = 0; v < MAX_VERTICES; v++) {
            if (((double)rand() / RAND_MAX) < SPARSITY) {
                local_edges[num_local_edges++] = (Edge){u, v, 0};
                row_degree[u]++;
            }
        }
    }
}

void sync_matching() {
    double t0 = MPI_Wtime();
    int global_matched[MAX_VERTICES];
    MPI_Allreduce(matched, global_matched, MAX_VERTICES, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    for (int i = 0; i < MAX_VERTICES; i++)
        matched[i] = global_matched[i];
    comm_time += MPI_Wtime() - t0;
}

void pick_singletons() {
    int start = rank * num_vertices_per_proc;
    int end = start + num_vertices_per_proc;
    for (int i = start; i < end; i++) {
        if (row_degree[i] == 1 && matched[i] == -1) {
            for (int e = 0; e < num_local_edges; e++) {
                if (local_edges[e].u == i && !local_edges[e].matched && matched[local_edges[e].v] == -1) {
                    matched[i] = local_edges[e].v;
                    matched[local_edges[e].v] = i;
                    local_edges[e].matched = 1;
                    row_degree[i]--;
                    break;
                }
            }
        }
    }
}

void pick_random() {
    int start = rank * num_vertices_per_proc;
    int end = start + num_vertices_per_proc;
    for (int i = start; i < end; i++) {
        if (matched[i] == -1 && row_degree[i] > 0) {
            for (int e = 0; e < num_local_edges; e++) {
                if (local_edges[e].u == i && !local_edges[e].matched && matched[local_edges[e].v] == -1) {
                    matched[i] = local_edges[e].v;
                    matched[local_edges[e].v] = i;
                    local_edges[e].matched = 1;
                    row_degree[i]--;
                    break;
                }
            }
        }
    }
}

int has_unmatched_vertices() {
    for (int i = 0; i < MAX_VERTICES; i++)
        if (matched[i] == -1) return 1;
    return 0;
}

void run_matching(int graph_id) {
    comm_time = 0.0;
    double start_time = 0.0, end_time = 0.0;

    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0) start_time = MPI_Wtime();

    int step = 0;
    while (step < MAX_SUPERSTEPS && has_unmatched_vertices()) {
        sync_matching();

        int local_singleton = 0, global_singleton = 0;
        for (int i = rank * num_vertices_per_proc; i < (rank + 1) * num_vertices_per_proc; i++) {
            if (row_degree[i] == 1 && matched[i] == -1) {
                local_singleton = 1;
                break;
            }
        }

        MPI_Allreduce(&local_singleton, &global_singleton, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);

        if (global_singleton)
            pick_singletons();
        else
            pick_random();

        MPI_Barrier(MPI_COMM_WORLD);
        step++;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0) end_time = MPI_Wtime();

    int local_matches = 0, total_matches = 0;
    for (int i = rank * num_vertices_per_proc; i < (rank + 1) * num_vertices_per_proc; i++)
        if (matched[i] != -1) local_matches++;

    MPI_Reduce(&local_matches, &total_matches, 1, MPI_INT, MPI_SUM, 0, MPI_COMM_WORLD);

    double total_comm;
    MPI_Reduce(&comm_time, &total_comm, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("Graph %d:\n", graph_id + 1);
        printf("  Set U = %d, Set V = %d\n", MAX_VERTICES / 2, MAX_VERTICES / 2);
        printf("  Total Matches: %d\n", total_matches / 2);
        printf("  Total Time: %.4f sec\n", end_time - start_time);
        printf("  Communication Overhead: %.4f sec\n\n", total_comm);
    }

    free(local_edges);
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    num_vertices_per_proc = MAX_VERTICES / size;

    for (int g = 0; g < NUM_GRAPHS; g++) {
        optimized_partition_and_generate(g);
        run_matching(g);
    }

    MPI_Finalize();
    return 0;
}

