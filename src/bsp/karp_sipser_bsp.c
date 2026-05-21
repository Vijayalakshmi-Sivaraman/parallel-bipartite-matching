#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <bsp.h>

#define MAX_EDGES 1000000  // Define based on the graph size
#define MAX_NODES 100000

typedef struct {
    int u, v; // Bipartite edge (U -> V)
} Edge;

int num_nodes, num_edges, p; 
Edge *edges;        // Edge list
bool *matched;      // Matched nodes
int *singleton_queue, singleton_count;  // Singleton queue
int *workload;      // Work per processor

void load_graph(char *filename);
void parallel_karp_sipser();
void pick_singleton_row();
void pick_random_row();
void steal_work();
void remove_matched(int u, int v);

void bsp_main() {
    bsp_begin(p);
    
    int pid = bsp_pid();  // Get processor ID
    parallel_karp_sipser();

    bsp_end();
}

void parallel_karp_sipser() {
    int pid = bsp_pid();
    int total_matched = 0;

    while (total_matched < num_nodes / 2) {
        bsp_sync(); // Synchronization step

        // Process incoming match requests
        if (singleton_count > 0) {
            pick_singleton_row();
        } else {
            pick_random_row();
        }

        // Steal work if some processors are idle
        steal_work();

        bsp_sync(); // Synchronize again
    }
}

// Picks a singleton row for matching
void pick_singleton_row() {
    if (singleton_count == 0) return;

    int i = singleton_queue[--singleton_count];
    for (int e = 0; e < num_edges; e++) {
        if (edges[e].u == i && !matched[edges[e].v]) {
            matched[i] = matched[edges[e].v] = true;
            remove_matched(i, edges[e].v);
            return;
        }
    }
}

// Picks a random row if no singleton exists
void pick_random_row() {
    for (int e = 0; e < num_edges; e++) {
        if (!matched[edges[e].u] && !matched[edges[e].v]) {
            matched[edges[e].u] = matched[edges[e].v] = true;
            remove_matched(edges[e].u, edges[e].v);
            return;
        }
    }
}

// Dynamic work stealing
void steal_work() {
    int pid = bsp_pid();
    int max_work_pid = 0, max_work = 0;

    for (int i = 0; i < p; i++) {
        if (workload[i] > max_work) {
            max_work = workload[i];
            max_work_pid = i;
        }
    }

    if (max_work_pid != pid) {
        int work_to_steal = max_work / 2;
        workload[max_work_pid] -= work_to_steal;
        workload[pid] += work_to_steal;
    }
}

// Removes matched nodes from the graph
void remove_matched(int u, int v) {
    for (int e = 0; e < num_edges; e++) {
        if (edges[e].u == u || edges[e].v == v) {
            edges[e].u = edges[e].v = -1;  // Mark as removed
        }
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Usage: %s <graph_file>\n", argv[0]);
        return 1;
    }

    bsp_init(bsp_main, argc, argv);
    load_graph(argv[1]);

    p = bsp_nprocs();
    matched = (bool *)calloc(num_nodes, sizeof(bool));
    singleton_queue = (int *)malloc(num_nodes * sizeof(int));
    workload = (int *)malloc(p * sizeof(int));

    bsp_main();  // Start parallel execution

    free(matched);
    free(singleton_queue);
    free(workload);
    free(edges);
    return 0;
}

// Loads the bipartite graph from a file
void load_graph(char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("Error opening file.\n");
        exit(1);
    }

    fscanf(file, "%d %d", &num_nodes, &num_edges);
    edges = (Edge *)malloc(num_edges * sizeof(Edge));

    for (int i = 0; i < num_edges; i++) {
        fscanf(file, "%d %d", &edges[i].u, &edges[i].v);
    }

    fclose(file);
}

