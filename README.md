# Parallel Maximum Cardinality Matching in Bipartite Graphs

An implementation of the Karp-Sipser parallel matching heuristic for sparse bipartite graphs, developed under faculty supervision. Two parallel formulations are explored: distributed-memory (MPI) and shared-memory with work stealing (BSP), evaluated on synthetic random graphs and a real-world user–item dataset.

---

## Problem

Maximum Cardinality Matching (MCM) asks for the largest set of vertex-disjoint edges in a graph. For bipartite graphs, the sequential Hopcroft-Karp algorithm solves this in O(E√V), but at scale this becomes a bottleneck. Parallel MCM is fundamentally harder than other graph problems — edges cannot be matched concurrently without risking conflicts — making synchronization and work distribution the central design challenges.

---

## Algorithm

Both implementations use the **Karp-Sipser heuristic**, which proceeds in barrier-synchronized supersteps:

1. **Singleton-priority phase** — vertices of degree 1 are matched first. This is provably safe: every maximum matching includes these edges, so singleton matches are conflict-free and can be executed in parallel without coordination.
2. **Greedy fallback** — when no singletons remain, each process greedily matches any available edge from its local partition.

The algorithm terminates when all vertices are matched or no further progress is possible within the superstep budget.

```
while unmatched vertices exist and step < MAX_SUPERSTEPS:
    sync_global_match_state()
    if any singleton vertex exists globally:
        match all local singletons
    else:
        greedily match first available local edge
    barrier_sync()
```

---

## Implementations

### MPI &mdash; `src/mpi/`

Targets distributed-memory clusters. The vertex set U is partitioned row-wise across **16 processes**; each process owns and generates edges only for its local block using a per-process seed. After each superstep, `MPI_Allreduce` synchronizes the global match state across all processes.

```
mpicc -O3 -Wall karp_sipser_mpi.c -o karp_sipser_mpi
mpirun -np 16 ./karp_sipser_mpi
```

### BSP &mdash; `src/bsp/`

Targets shared-memory multicore machines using the MulticoreBSP library (`bsp.h`). Extends the MPI approach with **dynamic work stealing**: processors with exhausted local partitions pull work from overloaded peers before the next `bsp_sync()`, reducing idle time under uneven degree distributions.

```
gcc -O2 karp_sipser_bsp.c -lbsp -o karp_sipser_bsp
```

---

## Experiments

Evaluated on 5 independent sparse random bipartite graphs (|U| = |V| = 1,000, edge sparsity ≈ 0.03%) using 16 MPI processes. Each graph is generated with a unique seed to ensure independence.

| Graph | Matches | Total Time (s) | Comm. Overhead (s) | Comm. (%) |
|------:|--------:|---------------:|-------------------:|----------:|
| 1     |     500 |         0.0439 |             0.0378 |      86.1 |
| 2     |     501 |         0.0150 |             0.0136 |      90.7 |
| 3     |     487 |         0.0150 |             0.0137 |      91.3 |
| 4     |     512 |         0.0150 |             0.0136 |      90.7 |
| 5     |     493 |         0.0150 |             0.0137 |      91.3 |

Raw output in [`results/mpi_output.txt`](results/mpi_output.txt).

### Observations

**Matching quality.** The algorithm consistently matches ~49.9% of the theoretical maximum (1,000 pairs). At this sparsity level, many vertices have no available edge partner, so this reflects the graph structure rather than algorithmic shortfall.

**Communication dominance.** 86–91% of total runtime is `MPI_Allreduce` synchronization. With 2,000 match slots being reduced globally each superstep, communication overhead outpaces compute time at this graph size — a strong signal that a sparse-update protocol (only broadcasting changed entries) would substantially improve scalability.

**Warmup effect.** Graph 1 runs ~3× slower than subsequent graphs (0.044s vs 0.015s), attributable to MPI library initialization and first-touch memory allocation; all subsequent graphs converge to a stable ~15ms.

**Convergence.** All instances converge well within the 100-superstep budget, indicating fast algorithmic convergence on sparse random graphs.

---

## Analysis Notebook

[`analysis/exploration.ipynb`](analysis/exploration.ipynb) traces the full development arc:

- Sequential Python reference implementation on toy graphs using NetworkX
- `multiprocessing.Pool`-based parallel Karp-Sipser on progressively larger synthetic graphs
- Correctness validation against NetworkX's built-in maximum matching
- Application to the **MovieLens 100K** user–item bipartite graph (2,625 nodes, 100,000 edges), where the parallel implementation recovers **1,347 matches**

---

## Repository Structure

```
├── src/
│   ├── mpi/                        MPI implementation (C, 16 processes)
│   └── bsp/                        BSP implementation with dynamic work stealing
├── analysis/                       Algorithm development and real-world case study
├── results/                        Raw timing and match data from experiments
├── background/                     Supporting parallel computing exercises
│   ├── 01-matrix-vector-mpi/
│   ├── 02-matrix-multiply-openmp/
│   └── 03-bitonic-sort-mpi/
└── Final_Report.pdf
```

---

## Background Work

The [`background/`](background/) directory contains parallel computing exercises completed during the same period, providing the MPI and OpenMP foundations for the matching research:

- **Matrix-vector multiplication (MPI)** — `Scatter` / `Bcast` / `Gather` communication patterns on a 400×400 system distributed across 16 processes
- **Dense matrix multiplication (OpenMP)** — thread scaling on a 2048×2048 problem with schedule comparison (static, dynamic, guided); **~27× speedup** at 32 threads
- **Bitonic sort (MPI)** — odd-even transposition sort using `MPI_Sendrecv` neighbor exchange, the same communication primitive used in the matching sync step

See [`background/README.md`](background/README.md) for detailed results.

---

## Technologies

| Layer | Tool |
|-------|------|
| Language | C (C99) |
| Distributed parallelism | Open MPI |
| Shared-memory parallelism | MulticoreBSP (`bsp.h`), OpenMP |
| Algorithm exploration | Python, NetworkX, mpi4py |
| Compute environment | HPC cluster (shared infrastructure) |

---

## Report

Full algorithmic analysis, theoretical bounds, and extended experimental discussion: [`Final_Report.pdf`](Final_Report.pdf)
