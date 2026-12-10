# National Social Issues and Analytical Statistics Engine

A high-performance, in-memory **ingestion, indexing, querying and analytics engine** for national social indicators of Pakistan, written in **C++17** with every core data structure and algorithm coded from scratch.

> **Course:** Data Structures and Algorithms (DSA) Lab — CSC-211 (DSA BED4 FA26)
> **Group 2:** Yahya Anas (SP25-BED-098) · Syed Haseeb Shah (SP25-BED-091)
> **Institution:** COMSATS University Islamabad

---

## Table of Contents

1. [Overview](#1-overview)
2. [The Problem](#2-the-problem)
3. [Features](#3-features)
4. [System Architecture](#4-system-architecture)
5. [Data Structures and Algorithms](#5-data-structures-and-algorithms)
6. [Statistical Methodology](#6-statistical-methodology)
7. [Datasets and Record Schema](#7-datasets-and-record-schema)
8. [Repository Structure](#8-repository-structure)
9. [Getting Started](#9-getting-started)
10. [Using the CLI](#10-using-the-cli)
11. [Testing](#11-testing)
12. [Benchmarking](#12-benchmarking)
13. [Custom-Implementation Policy](#13-custom-implementation-policy)
14. [Team and Work Division](#14-team-and-work-division)
15. [References](#15-references)

---

## 1. Overview

National social statistics in Pakistan — literacy, unemployment, inflation, healthcare access, crime and poverty — are published as separate, flat tables by the Pakistan Bureau of Statistics (PBS), provincial departments and international portals such as World Bank Open Data. Analysing them usually means scanning spreadsheets row by row.

This project treats that as a **systems problem**. Each regional observation becomes a record. The records are loaded once into a contiguous store, and five independent indexes point into that store through integer handles (no data is duplicated). Each common query shape is then answered by the data structure best suited to it:

| Query | Naive approach | Our structure | Cost |
|---|---|---|---|
| Look up a district by code | Linear scan, O(n) | Hash table | **O(1)** average |
| Districts with unemployment between 8% and 15% | Full scan, O(n) | AVL tree | **O(log n + m)** |
| Top-K most critical crisis zones | Full sort, O(n log n) | Max-heap | **O(n + k log n)** |
| Autocomplete a district or indicator name | Substring scan, O(n · L) | Trie | **O(L + s)** |
| Clusters of neighbouring high-severity districts | Pairwise checks, O(n²) | Graph + BFS/DFS | **O(V + E)** |
| Best route from a resource hub | — | Dijkstra (min-heap) | **O((V + E) log V)** |

## 2. The Problem

Holding multi-dimensional indicator data as flat tables creates five computational bottlenecks:

1. **Record lookup** — finding one district's record by code costs O(n) every time.
2. **Range filtering** — every threshold query (e.g. unemployment 8–15%) is a full O(n) scan with unordered results.
3. **Top-K prioritisation** — sorting everything costs O(n log n) when only K results are needed.
4. **Name and category search** — substring matching costs O(n · L) per query.
5. **Relational and statistical analysis** — clustering adjacent districts, routing resources and correlating indicators pairwise all grow towards O(n²).

The engine ingests the data once, builds complementary indexes over it, and answers each query class in sub-linear or output-sensitive time, while computing exact statistics without any external library.

## 3. Features

- **Point lookup** of any district or issue record by region code.
- **Range queries** on severity or any indicator, returned already in sorted order.
- **Top-K crisis zones** ranked by a composite Severity Index.
- **Prefix search / autocomplete** for districts, indicators and policy categories.
- **Crisis-cluster detection** — connected groups of neighbouring districts above a severity threshold.
- **Resource routing** — least-cost paths from a resource hub to under-served districts.
- **Multi-criteria ranking** with a stable Merge Sort (severity, then population/poverty as tie-breakers).
- **Descriptive statistics** — mean, median, variance, standard deviation, coefficient of variation.
- **Running median** of a data stream using a dual heap.
- **Pearson correlation** between any two indicators.
- **Validated CSV ingestion** that counts and reports malformed rows instead of dropping them silently.
- **Benchmark harness** comparing every indexed operation against its naive baseline from 10³ to 10⁶ records.

## 4. System Architecture

The engine is a five-stage pipeline:

```
+---------------------------------------------+
| 1. DATA INGESTION                           |
| CSV / JSON files (PBS, World Bank extracts) |
+---------------------------------------------+
                      |
                      v
+---------------------------------------------+
| 2. PARSING AND CLEANING                     |
| tokenise, type-check, impute, normalise     |
+---------------------------------------------+
                      |
                      v
+---------------------------------------------+
| 3. MULTI-STRUCTURE INDEXING LAYER           |
| Record store : dynamic array                |
| Hash table   : region code -> record        |
| AVL tree     : severity key -> ordered set  |
| Max-heap     : Top-K crisis zones           |
| Trie         : name / category prefixes     |
| Graph (adj. list): district links           |
+---------------------------------------------+
                      |
                      v
+---------------------------------------------+
| 4. STATISTICAL AND GRAPH ANALYTICS ENGINE   |
| Merge Sort, Quickselect, dual-heap median   |
| mean, variance, std. dev., Pearson r        |
| BFS/DFS clusters, Dijkstra routing          |
+---------------------------------------------+
                      |
                      v
+---------------------------------------------+
| 5. CLI AND REPORT GENERATOR                 |
| query shell, ranked reports, benchmarks     |
+---------------------------------------------+
```

**Key design idea:** records are stored **once** in the record store. The hash table, AVL tree, heap, trie and graph hold only integer record handles, so adding an index costs memory for pointers, not for copies of the data.

## 5. Data Structures and Algorithms

Notation: *n* = records, *m* = results returned, *k* = Top-K size, *L* = key length, *V*/*E* = graph vertices/edges, *s* = characters in matches.

| Module | Data structure / algorithm | Role | Time (best / average / worst) | Space |
|---|---|---|---|---|
| **M1** Record store | Custom dynamic array `Vector<T>` (doubling growth) | Holds one record per district-indicator-year; cache-friendly for column statistics | Append O(1) / O(1) amortised / O(n) on resize; index O(1) | O(n) |
| **M2** Region registry | Hash table, separate chaining, load factor ≤ 0.75 with rehashing | Fetch a record by region code or issue ID | O(1) / O(1) / O(n) | O(n + b) |
| **M3** Severity range index | AVL tree keyed on (severity, region code) | Range queries and sorted severity order without re-sorting | Search O(1) / O(log n) / O(log n); range O(log n + m) | O(n) |
| **M4** Crisis priority queue | Binary max-heap on Severity Index | Extract Top-K critical zones; linear-time build | Build O(n); extract-max O(log n); Top-K O(n + k log n) | O(n) |
| **M5** Indicator search | Trie (prefix tree) | Autocomplete districts, indicators, categories | Insert/search O(L); prefix enumeration O(L + s) | O(σ · N · L) worst |
| **M6** Regional graph | Weighted graph, adjacency list | Models neighbouring districts; weight = distance or inverse correlation | Build O(V + E); edge lookup O(deg v) | O(V + E) |
| **M7** Cluster detection | BFS and DFS on a thresholded subgraph | Finds connected groups of high-severity districts | O(V + E) | O(V) |
| **M8** Resource routing | Dijkstra's algorithm with a binary min-heap | Least-cost paths from a resource hub | O((V + E) log V) | O(V) |
| **M9** Multi-criteria ranking | Merge Sort (stable, composite comparator); Quick Sort as baseline | Rank by severity, then population/poverty | Merge O(n log n); Quick O(n log n) avg, O(n²) worst | Merge O(n); Quick O(log n) |
| **M10** Median | Quickselect; dual heap (max-heap + min-heap) | One-off median and streaming running median | Quickselect O(n) avg; dual-heap insert O(log n), read O(1) | O(1) / O(n) |
| **M11** Descriptive statistics | Single-pass mean, Welford variance, Pearson r | Dispersion and correlation without storing intermediates | O(n) | O(1) |
| **M12** CLI and reports | Command parser and formatter | Interactive queries, reports, benchmark runner | O(output) + query cost | O(output) |

**Worst-case notes**

- The hash table degrades to O(n) only if every key collides. A polynomial string hash, a prime bucket count and rehashing at load factor 0.75 make this negligible on region codes.
- AVL rebalancing keeps the height at most 1.44 log₂(n + 2), so its worst case equals its average case.
- Quick Sort's O(n²) worst case is mitigated with a median-of-three pivot; Quickselect uses the same pivot rule.

## 6. Statistical Methodology

All formulas are computed by the project's own code in one pass or a bounded number of passes.

### 6.1 Normalisation and Severity Index

Each indicator is min-max scaled to [0, 1] and oriented so that **a larger value always means worse conditions**. "Higher is better" indicators (literacy, healthcare access) are inverted.

```
x̃ij = (xij − min xij) / (max xij − min xij)
dij  = x̃ij          if higher is worse
       1 − x̃ij      if higher is better
```

The composite **Severity Index** of region *i* is a weighted sum on a 0–100 scale:

```
SIi = 100 × Σj wj · dij        where wj ≥ 0 and Σ wj = 1
```

Default weights (configurable):

| Indicator | Weight |
|---|---|
| Poverty | 0.25 |
| Unemployment | 0.20 |
| Literacy | 0.15 |
| Healthcare access | 0.15 |
| Inflation | 0.15 |
| Crime index | 0.10 |

Both the AVL tree and the max-heap are keyed on SIi.

### 6.2 Central Tendency and Dispersion

- **Mean** — one pass.
- **Median** — middle order statistic via Quickselect, or read from the dual heap's roots; the two middle values are averaged when *n* is even.
- **Variance and standard deviation** — Welford's single-pass recurrence, which avoids the cancellation error of the naive sum-of-squares formula:

```
Mk = Mk−1 + (xk − Mk−1) / k
Sk = Sk−1 + (xk − Mk−1)(xk − Mk)
s² = Sn / (n − 1),   s = √s²
```

- **Coefficient of variation** CV = s / x̄, to compare dispersion across indicators in different units.

### 6.3 Regional Correlation

Pearson's *r* between indicators X and Y over *n* regions, computed in one pass over paired values. It lies in [−1, 1] and is undefined when either indicator has zero variance.

```
r = Σ(xi − x̄)(yi − ȳ) / ( √Σ(xi − x̄)² · √Σ(yi − ȳ)² )
```

### 6.4 Graph Metrics

- **Vertices** are districts; an **edge** joins two districts that share a border.
- **Edge weight** is the distance δ(u, v) in km between district centroids.
- **Dijkstra** gives the least-cost distance δ(h, i) from a resource hub *h*.
- **Resource-access priority** discounts severity by remoteness:

```
Pi = SIi / (1 + δ(h, i) / δmax)
```

- **Crisis clusters** are the connected components (found by BFS) of the subgraph of districts with SIi ≥ τ (default τ = 60). Clusters are ranked by size and mean severity.

## 7. Datasets and Record Schema

### 7.1 Data sources

| Source | Indicators | Native format | Handling |
|---|---|---|---|
| [Pakistan Bureau of Statistics](https://www.pbs.gov.pk) | Labour force and unemployment, consumer price inflation, social and living standards measures (literacy, health access) | PDF / Excel tables | Exported to CSV, cleaned by the ingestion module |
| [World Bank Open Data](https://data.worldbank.org) | Pakistan series for poverty, literacy, unemployment, health access, inflation | CSV / JSON | Parsed directly |
| Synthetic generator (project code) | Same schema, 10³ to 10⁶ records | Generated CSV | Scalability benchmarks only; always labelled synthetic |

District-level coverage varies by indicator and year, so the **real datasets validate correctness** on actual figures, while the **synthetic datasets test scalability**.

### 7.2 Record schema

| Field | Type | Description |
|---|---|---|
| `regionCode` | `char[12]` | Unique region/district code — hash table key |
| `regionName` | `char[48]` | Name — trie key |
| `province` | `char[24]` | Province for grouping and reports |
| `year` | `int` | Observation year |
| `indicatorId` | `int` | Indicator identifier (literacy, unemployment, …) |
| `value` | `double` | Raw indicator value |
| `severity` | `double` | Derived Severity Index in [0, 100] — AVL and heap key |

## 8. Repository Structure

```
.
├── README.md
├── Makefile
├── include/                 # Header files (one per structure/module)
│   ├── Vector.h             # M1  custom dynamic array
│   ├── HashTable.h          # M2  chained hash table
│   ├── AVLTree.h            # M3  AVL tree with range query
│   ├── MaxHeap.h            # M4  binary max-heap / Top-K
│   ├── Trie.h               # M5  prefix tree
│   ├── Graph.h              # M6–M8 weighted graph, BFS, DFS, Dijkstra
│   ├── Sorting.h            # M9  Merge Sort, Quick Sort
│   ├── Statistics.h         # M10–M11 Quickselect, dual-heap median, Welford, Pearson, Severity Index
│   ├── Record.h             # record schema
│   └── CsvParser.h          # ingestion and cleaning
├── src/                     # Implementations + CLI (M12)
│   └── main.cpp
├── tests/                   # Unit tests for every public operation
├── benchmarks/              # Naive-vs-indexed benchmark harness
├── data/
│   ├── raw/                 # Original PBS / World Bank downloads
│   ├── clean/               # Cleaned CSVs used by the engine
│   └── synthetic/           # Generated benchmark datasets
└── docs/                    # Project proposal and final report
```

## 9. Getting Started

### Prerequisites

- A C++17 compiler — **g++ (GCC) 9 or later** recommended
- **make**
- Git

On Windows, use MinGW-w64, MSYS2 or WSL.

### Clone and build

```bash
git clone https://github.com/yahyaanas2005/national-social-issues-statistics-engine.git
cd national-social-issues-statistics-engine
make
```

The project compiles with:

```bash
g++ -std=c++17 -O2 -Wall -Wextra
```

### Run

```bash
./engine data/clean/pakistan_indicators.csv
```

## 10. Using the CLI

After loading a dataset, the engine opens an interactive query shell. Typical commands:

| Command | What it does | Structure used |
|---|---|---|
| `lookup <regionCode>` | Show one district's record | Hash table |
| `range <low> <high>` | Districts with severity in [low, high], sorted | AVL tree |
| `topk <k>` | The k most critical crisis zones | Max-heap |
| `search <prefix>` | Autocomplete districts/indicators | Trie |
| `clusters [threshold]` | Connected high-severity clusters (default 60) | Graph + BFS |
| `route <hubCode>` | Least-cost paths from a resource hub | Dijkstra |
| `rank` | Multi-criteria ranking report | Merge Sort |
| `stats <indicator>` | Mean, median, variance, std. dev., CV | Statistics module |
| `corr <indicatorA> <indicatorB>` | Pearson correlation | Statistics module |
| `benchmark` | Run naive-vs-indexed timings | Benchmark harness |
| `help` / `exit` | Help / quit | — |

## 11. Testing

```bash
make test
```

| Metric | Target | Method |
|---|---|---|
| Functional correctness | 100% of unit tests pass for every structure | Assertion harness; results compared against brute-force output on the same data |
| Numerical accuracy | Mean, variance and Pearson r agree with a reference spreadsheet within 10⁻⁶ | Side-by-side check on the real datasets |
| Structural invariants | AVL balance factor stays in {−1, 0, 1}; heap property holds after every operation | Invariant-check functions run in the tests |
| Data quality | Malformed rows are counted and reported, not dropped silently | Ingestion report |

## 12. Benchmarking

```bash
make benchmark
```

Each operation is timed on **n = 10³, 10⁴, 10⁵ and 10⁶** records, using the median of at least five runs after a warm-up run.

| Operation | Naive baseline | Indexed method | Expected scaling (naive vs indexed) |
|---|---|---|---|
| Lookup by region code | Linear scan | Hash table | O(n) vs O(1) |
| Range query (8% to 15%) | Full scan + sort of matches | AVL range query | O(n) vs O(log n + m) |
| Top-K critical zones | Full sort | Max-heap | O(n log n) vs O(n + k log n) |
| Prefix autocomplete | Substring comparison | Trie | O(n · L) vs O(L + s) |
| Running median | Re-sort on every arrival | Dual-heap median | O(n log n) vs O(log n) per insert |
| Region similarity | Nested loops | Graph neighbours only | O(n²) vs O(V + E) |
| Sorting | Insertion sort (10³–10⁴ only) | Merge Sort | O(n²) vs O(n log n) |

The target is a speed-up that grows with *n* and exceeds **100×** for lookup and range queries at n = 10⁶. This is a goal to be tested, not a guaranteed figure; the benchmark report states the measured values whatever they turn out to be.

## 13. Custom-Implementation Policy

Every data structure and algorithm listed above is written by the team. The following are **not used in core logic**:

`std::vector`, `std::map`, `std::unordered_map`, `std::set`, `std::priority_queue`, `std::sort`, `std::nth_element`, SQL engines, and statistical libraries.

Standard library use is limited to I/O, strings for parsing, and timing (`<chrono>`) in the benchmark harness.

## 14. Team and Work Division

Each member owns a complete vertical slice — implementation through unit tests — and both share design, integration and reporting.

| WBS | Work package | Owner |
|---|---|---|
| 1.0 | Requirements, record schema, architecture design | Both |
| 2.1 | Record store, CSV/JSON parser, cleaning and normalisation | Yahya Anas |
| 2.2 | Hash table with chaining and rehashing (M2) | Yahya Anas |
| 2.3 | AVL tree with range query (M3) | Yahya Anas |
| 2.4 | Merge Sort, Quick Sort, composite comparators (M9) | Yahya Anas |
| 3.1 | Binary max-heap and Top-K extraction (M4) | Syed Haseeb Shah |
| 3.2 | Trie with prefix autocomplete (M5) | Syed Haseeb Shah |
| 3.3 | Weighted graph, BFS, DFS, Dijkstra (M6–M8) | Syed Haseeb Shah |
| 3.4 | Quickselect, dual-heap median, Welford, Pearson r, Severity Index (M10–M11) | Syed Haseeb Shah |
| 4.0 | Dataset acquisition and integration (PBS, World Bank) | Yahya Anas |
| 5.0 | Command-line interface and report generator (M12) | Syed Haseeb Shah |
| 6.0 | Benchmark harness and complexity analysis | Both (Yahya: timing; Haseeb: graph and statistics cases) |
| 7.0 | Integration testing, final report, demonstration | Both |

## 15. References

1. T. H. Cormen, C. E. Leiserson, R. L. Rivest and C. Stein, *Introduction to Algorithms*, 4th ed. MIT Press, 2022.
2. R. Sedgewick and K. Wayne, *Algorithms*, 4th ed. Addison-Wesley, 2011.
3. D. E. Knuth, *The Art of Computer Programming, Vol. 3: Sorting and Searching*, 2nd ed. Addison-Wesley, 1998.
4. G. M. Adelson-Velsky and E. M. Landis, "An algorithm for the organization of information," *Doklady Akademii Nauk SSSR*, vol. 146, no. 2, pp. 263–266, 1962.
5. Pakistan Bureau of Statistics, Government of Pakistan — https://www.pbs.gov.pk
6. World Bank, "World Bank Open Data" — https://data.worldbank.org
7. E. W. Dijkstra, "A note on two problems in connexion with graphs," *Numerische Mathematik*, vol. 1, no. 1, pp. 269–271, 1959.

---

*Developed for the DSA Lab (CSC-211) at COMSATS University Islamabad.*
