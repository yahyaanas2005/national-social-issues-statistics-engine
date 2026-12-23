# Benchmark results

Synthetic records (seeded RNG), compiled with `g++ -std=c++17 -O2`. Times are per operation unless stated; each cell is the mean of the repetitions described in `bench/bench.cpp`.

### 1. Lookup by region code

Time per query. Naive = linear scan comparing codes; indexed = chained hash table.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive: linear scan, O(n) | 916 ns | 7.38 us | 84.63 us | 565.88 us | 0.93 |
| Hash table, O(1) | 15 ns | 30 ns | 87 ns | 182 ns | 0.36 |
| **Speed-up (naive / indexed)** | **62.6x** | **248.9x** | **976.0x** | **3111.2x** | |

### 2. Range query (window of width 0.1 on a 0-100 key, about 0.1% of records)

Time per query. The AVL result is also returned in sorted key order; the scan result is unordered.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive: full scan, O(n) | 1.58 us | 26.23 us | 265.60 us | 3.36 ms | 1.11 |
| AVL range query, O(log n + m) | 64 ns | 190 ns | 2.37 us | 45.34 us | 0.95 |
| **Speed-up (naive / indexed)** | **24.8x** | **137.8x** | **112.2x** | **74.1x** | |

### 2b. Range query returning about 10 records at every n

Time per query. The result size is fixed, so the AVL cost should grow only like log n.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive: full scan, O(n) | 1.80 us | 25.90 us | 279.74 us | 3.14 ms | 1.08 |
| AVL range query, O(log n + m) | 96 ns | 183 ns | 706 ns | 2.30 us | 0.46 |
| **Speed-up (naive / indexed)** | **18.7x** | **141.3x** | **396.2x** | **1360.8x** | |

### 3. Top-K crisis zones (K = 10)

Time per request. Naive A sorts a fresh copy each time; Naive B is a stronger baseline (one pass keeping the best 10). The max-heap is built once (last row) and each request then costs O(k log k). Speed-up is measured against Naive B.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive A: copy + full Merge Sort, O(n log n) | 41.87 us | 706.36 us | 9.77 ms | 130.56 ms | 1.16 |
| Naive B: one pass keeping best 10, O(n k) | 842 ns | 4.82 us | 41.85 us | 727.94 us | 0.98 |
| Max-heap Top-K, O(k log k) after build | 87 ns | 87 ns | 145 ns | 89 ns | 0.00 |
| Max-heap build (heapify), O(n) one-off | 11.29 us | 111.83 us | 1.46 ms | 15.61 ms | 1.05 |
| **Speed-up (naive / indexed)** | **9.6x** | **55.7x** | **288.0x** | **8220.1x** | |

### 4. Prefix search (4-letter prefix, all matches returned)

Time per query.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive: scan all names, O(n*L) | 1.37 us | 14.00 us | 144.63 us | 2.54 ms | 1.09 |
| Trie prefix search, O(L + s) | 92 ns | 217 ns | 1.24 us | 4.35 us | 0.56 |
| **Speed-up (naive / indexed)** | **14.9x** | **64.6x** | **117.0x** | **583.2x** | |

### 5. Sorting n random values

Total time to sort. Insertion sort is skipped at n = 1,000,000 (it would take minutes).

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Insertion sort, O(n^2) | 116.18 us | 10.08 ms | 1.08 s | - | 1.98 |
| Merge Sort, O(n log n) | 42.31 us | 656.06 us | 8.59 ms | 102.22 ms | 1.13 |
| Quick Sort (median-of-3), O(n log n) avg | 16.44 us | 471.52 us | 6.00 ms | 72.67 ms | 1.22 |
| **Speed-up (naive / indexed)** | **2.7x** | **15.4x** | **125.6x** | - | |

### 6. One-off median

Total time for one median of n values.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive: sort then pick middle, O(n log n) | 36.71 us | 652.05 us | 9.17 ms | 102.92 ms | 1.15 |
| Quickselect, O(n) average | 6.14 us | 105.36 us | 1.14 ms | 12.63 ms | 1.10 |
| **Speed-up (naive / indexed)** | **6.0x** | **6.2x** | **8.0x** | **8.2x** | |

### 7. Streaming median

Total time to process all n arrivals and keep the median current. The naive method is skipped above n = 10,000.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Naive: re-sort after every arrival | 19.10 ms | 3.21 s | - | - | 2.23 |
| Dual-heap running median | 46.62 us | 512.59 us | 5.39 ms | 56.07 ms | 1.03 |
| **Speed-up (naive / indexed)** | **409.8x** | **6266.2x** | - | - | |

### 8. Graph algorithms on a weighted grid graph (V = floor(sqrt(n))^2)

Total time for one full run. Near-linear growth confirms O(V+E) and O((V+E) log V).

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| BFS components, O(V+E) | 4.25 us | 51.08 us | 2.05 ms | 33.95 ms | 1.30 |
| DFS components, O(V+E) | 6.48 us | 66.64 us | 1.72 ms | 23.25 ms | 1.19 |
| Dijkstra, O((V+E) log V) | 30.76 us | 747.75 us | 12.60 ms | 170.96 ms | 1.25 |

### 9. One-off build cost of each index

Total time to build the index over n records.

| Method | n = 1000 | n = 10000 | n = 100000 | n = 1000000 | log-log slope |
|---|---|---|---|---|---|
| Hash table build (n inserts) | 38.31 us | 320.88 us | 4.66 ms | 56.41 ms | 1.06 |
| AVL tree build (n inserts) | 113.39 us | 1.25 ms | 28.63 ms | 1.19 s | 1.34 |
| Trie build (n names) | 169.91 us | 2.20 ms | 79.38 ms | 2.53 s | 1.39 |
| Heap build (heapify) | 11.29 us | 111.83 us | 1.46 ms | 15.61 ms | 1.05 |

Slope guide: log-log slope of time against n between the smallest and largest n measured. About 0 = constant, about 1 = linear, about 2 = quadratic, between 0 and 0.3 = logarithmic-like growth.
