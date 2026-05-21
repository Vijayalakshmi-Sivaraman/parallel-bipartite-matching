# Background

Parallel algorithm exercises completed during the same period as the main matching research. These cover the MPI and OpenMP primitives — scatter/gather, barrier synchronization, neighbor exchange — that form the building blocks of the matching implementations.

---

## Contents

| Directory | Problem | Techniques |
|-----------|---------|------------|
| `01-matrix-vector-mpi/` | Matrix-vector multiplication | `MPI_Scatter`, `MPI_Bcast`, `MPI_Gather` |
| `02-matrix-multiply-openmp/` | Dense matrix multiplication | `#pragma omp parallel for`, schedule comparison |
| `03-bitonic-sort-mpi/` | Bitonic / odd-even transposition sort | `MPI_Sendrecv`, distributed sort network |

---

## OpenMP Scheduling Comparison — `02-matrix-multiply-openmp/`

2048×2048 matrix multiplication benchmarked across four OpenMP scheduling strategies and six thread counts:

| Threads | Dynamic (s) | Guided (s) | Static (s) | Static,8 (s) |
|--------:|------------:|-----------:|-----------:|-------------:|
|       1 |       615.4 |      450.9 |      696.1 |        706.5 |
|       2 |       295.8 |      229.8 |      347.9 |        357.3 |
|       4 |       145.2 |      120.0 |      177.6 |        178.5 |
|       8 |        70.0 |       60.5 |       88.7 |         88.3 |
|      16 |        35.6 |       31.9 |       45.6 |         48.5 |
|      32 |        19.4 |       16.8 |       33.3 |         34.2 |

Guided scheduling achieves the best single-thread baseline and maintains competitive speedup throughout. At 32 threads, dynamic and guided converge to near-linear speedup (~27×); static schedules show higher overhead at scale due to load imbalance on the inner loop.

---

## MPI Bitonic Sort — `03-bitonic-sort-mpi/`

Odd-even transposition sort distributed across 8 processes. Demonstrates the `MPI_Sendrecv`-based compare-split operation where neighboring processes exchange and merge their local arrays each phase — the same point-to-point pattern used for match state propagation in the BSP matching implementation.
