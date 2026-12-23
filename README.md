# National Social Issues and Analytical Statistics Engine

**DSA Lab Terminal Project (Group 2), Data Structures and Algorithms, BED4 FA26**

A high-performance, in-memory **ingestion, indexing, querying and statistical analytics engine** for
national socio-economic indicators (poverty, unemployment, literacy, healthcare access, inflation, crime)
across districts, written in **C++17** with **every data structure and algorithm coded from scratch**.
It does not use the STL containers, `std::sort`, SQL, `pandas` or any statistics library for its core logic.

| Group member | Registration No. |
|---|---|
| Yahya Anas | SP25-BED-098 |
| Syed Haseeb Shah | SP25-BED-091 |

> **Data note (please read).** The CSV in `data/` uses real district names and approximate centroids,
> but its **indicator values are synthetic** (seeded pseudo-random, province-level tendencies). They are
> **not official statistics** and must not be quoted as findings about real districts. The engine reads any CSV
> in the same 12-column layout, so a real Pakistan Bureau of Statistics or World Bank extract can be dropped in
> (see [Using real data](#using-real-data)). Benchmarks for 10^3 to 10^6 records use generated synthetic data by design.

---

## 1. What problem does it solve?

Social indicators arrive as flat tables, so every question (find a district, list districts with unemployment
between 8% and 15%, rank the worst ten, autocomplete a name, find clusters of neighbouring crisis districts,
correlate two indicators) is answered by scanning every row: O(n) per query, O(n log n) to rank, O(n^2) to compare
all pairs. The engine ingests the data once, builds five complementary indexes over a single record store, and answers
each query class in constant, logarithmic or output-sensitive time.

## 2. Architecture

```
+---------------------------------------------+
| 1. DATA INGESTION                           |
| CSV files (PBS / World Bank style extracts) |
+---------------------------------------------+
                      |
                      v
+---------------------------------------------+
| 2. PARSING AND CLEANING                     |
| validate fields, ranges, duplicates, coords |
+---------------------------------------------+
                      |
                      v
+---------------------------------------------+
| 3. MULTI-STRUCTURE INDEXING LAYER           |
| Record store : dynamic array (Vector<T>)    |
| Hash table   : region code -> record        |
| AVL trees    : one per indicator + severity |
| Max-heap     : Top-K crisis zones           |
| Trie         : name prefix search           |
| Graph (adj. list): district proximity       |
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

### Module to data structure mapping

n = records, m = results returned, k = Top-K size, L = key length, V/E = graph vertices/edges.

| Module | File | Structure / algorithm | Time (best / avg / worst) | Space |
|---|---|---|---|---|
| Record store | `include/dsa/vector.hpp` | Dynamic array, doubling growth | append O(1) / O(1) amortised / O(n); access O(1) | O(n) |
| Region registry | `hashtable.hpp` | Separate-chaining hash table, polynomial hash, prime bucket counts, rehash at load 0.75 | O(1) / O(1) / O(n) | O(n + buckets) |
| Range index | `avl.hpp` | AVL tree keyed on (value, id) | search/insert/delete O(log n) (height <= 1.44 log2(n+2)); range query O(log n + m) | O(n) |
| Crisis queue | `heap.hpp` | Binary heap (max or min), bottom-up build, non-destructive Top-K via auxiliary index heap | build O(n); push/pop O(log n); Top-K O(k log k) after build | O(n) |
| Name search | `trie.hpp` | Case-insensitive trie, sorted first-child/next-sibling lists | insert/find O(L); prefix enumeration O(L + s) | O(total characters) |
| Regional graph | `graph.hpp` | Weighted undirected adjacency list | build O(V + E) | O(V + E) |
| Cluster detection | `graph.hpp` | BFS and DFS connected components (with active-vertex mask) | O(V + E) | O(V) |
| Resource routing | `graph.hpp` | Dijkstra with binary min-heap | O((V + E) log V) | O(V) |
| Ranking | `sorting.hpp` | Merge Sort (stable), Quick Sort (median-of-3), Insertion Sort (baseline) | merge O(n log n) always; quick O(n log n) avg, O(n^2) worst | merge O(n); quick O(log n) |
| Median | `sorting.hpp`, `stats.hpp` | Quickselect; dual-heap running median | quickselect O(n) avg; running median insert O(log n), read O(1) | O(1) / O(n) |
| Statistics | `stats.hpp` | Mean, Welford variance and std. dev., one-pass Pearson r | O(n) | O(1) |
| Engine + CLI | `engine.hpp`, `src/main.cpp` | Glue, CSV parser, Severity Index, report | O(output) + query cost | O(n) |

## 3. Statistical methodology

Each indicator is min-max normalised to [0, 1] and oriented so that larger always means worse
(literacy and healthcare are inverted). The **Severity Index** is

`SI_i = 100 * sum_j w_j * d_ij`, weights `w` = poverty 0.25, unemployment 0.20, literacy 0.15,
healthcare 0.15, inflation 0.15, crime 0.10 (sum = 1, configurable in `Engine::weights`).

* Variance uses **Welford's** single-pass recurrence (numerically stable); the median uses Quickselect.
* **Pearson r** is computed in one pass with co-moment updates and reports "undefined" for zero variance.
* **Crisis clusters**: BFS connected components of the subgraph of districts with `SI >= tau` (default 55).
* **Resource-access priority** from a hub `h`: `P_i = SI_i / (1 + dist(h,i) / dist_max)`, with `dist` from Dijkstra.
* The **graph** joins each district to its 4 nearest districts by great-circle (haversine) distance, a
  proximity graph and not a map of administrative borders.

## 4. Project structure

```
include/dsa/    util, vector, hashtable, avl, heap, trie, graph, sorting, stats, engine  (all custom, header-only)
src/main.cpp    command-line interface / interactive shell
tests/          test_all.cpp - unit tests + randomised cross-checks against brute force (20,100 checks)
bench/          bench.cpp - naive vs indexed benchmark, 10^3 .. 10^6 records
tools/          gen_data.cpp - writes the synthetic sample CSV
data/           pakistan_districts_synthetic.csv (61 districts, SYNTHETIC values)
results/        benchmark_results.md / .csv (output of the benchmark)
docs/           sample_report.txt (output of the `report` command)
Makefile
```

## 5. Build and run

Requirements: a C++17 compiler (`g++` 9 or newer) and `make`. No external libraries.

```bash
make              # builds engine, gen_data, test_all, run_bench
make test         # runs all unit tests
make run          # interactive shell on the sample data
./engine data/pakistan_districts_synthetic.csv top 5      # one-shot command
make benchmark    # re-runs the benchmark (about 15 seconds), writes results/
```

Without `make`: `g++ -std=c++17 -O2 -Wall -Wextra -o engine src/main.cpp`.

### Commands

| Command | Meaning | Structure used |
|---|---|---|
| `get <code>` | one region by code | hash table |
| `range <indicator or severity> <lo> <hi>` | all regions with value in [lo, hi], ascending | AVL tree |
| `top <k>` | the k highest-severity regions | max-heap |
| `search <prefix>` | autocomplete on region names | trie |
| `rank [n]` | ranking by severity, then poverty, then name | Merge Sort |
| `stats <indicator or severity>` | mean, median, variance, std dev, CV, min, max | Welford, Quickselect |
| `corr <a> <b>` | Pearson correlation | one-pass co-moments |
| `clusters [tau]` | clusters of adjacent regions with severity >= tau | BFS |
| `route [hub] [n]` | highest-priority regions by shortest path from a hub | Dijkstra |
| `report [file]` | full analytical report (see `docs/sample_report.txt`) | all |

Indicators: `poverty unemployment literacy healthcare inflation crime severity`.

### Example session (real output on the sample data)

```
$ ./engine data/pakistan_districts_synthetic.csv get PB-01
PB-01    Lahore             Punjab              SI= 41.9  pov=23.6 unemp= 4.9 lit=73.3 health=57.3 infl=10.6 crime=49.2

$ ./engine data/pakistan_districts_synthetic.csv range unemployment 8 9.1
6 regions with unemployment in [8.00, 9.10] (ascending):
KP-02    Mardan             Khyber Pakhtunkhwa  SI= 55.1  pov=18.7 unemp= 8.1 lit=48.2 health=62.7 infl=11.9 crime=44.6
BL-01    Quetta             Balochistan         SI= 81.4  pov=43.2 unemp= 8.2 lit=41.5 health=35.3 infl=12.5 crime=43.3
KP-06    Bannu              Khyber Pakhtunkhwa  SI= 62.8  pov=27.1 unemp= 8.7 lit=51.7 health=52.1 infl=11.6 crime=43.4
KP-08    Mansehra           Khyber Pakhtunkhwa  SI= 54.3  pov=20.3 unemp= 8.9 lit=52.2 health=50.0 infl=11.4 crime=26.6
BL-09    Kalat              Balochistan         SI= 84.3  pov=47.9 unemp= 9.0 lit=43.9 health=35.9 infl=12.5 crime=38.9
KP-04    Swat               Khyber Pakhtunkhwa  SI= 55.6  pov=18.9 unemp= 9.1 lit=52.3 health=60.0 infl=12.6 crime=29.8

$ ./engine data/pakistan_districts_synthetic.csv top 3
Top 3 crisis zones (max-heap):
 1. BL-09    Kalat              Balochistan         SI= 84.3  pov=47.9 unemp= 9.0 lit=43.9 health=35.9 infl=12.5 crime=38.9
 2. BL-01    Quetta             Balochistan         SI= 81.4  pov=43.2 unemp= 8.2 lit=41.5 health=35.3 infl=12.5 crime=43.3
 3. BL-05    Sibi               Balochistan         SI= 81.3  pov=37.8 unemp= 9.8 lit=36.0 health=30.6 infl=11.8 crime=36.5

$ ./engine data/pakistan_districts_synthetic.csv search ka
3 match(es) for prefix 'ka':
BL-09    Kalat              Balochistan         SI= 84.3  pov=47.9 unemp= 9.0 lit=43.9 health=35.9 infl=12.5 crime=38.9
SD-01    Karachi            Sindh               SI= 57.2  pov=23.9 unemp= 7.6 lit=58.7 health=51.8 infl=12.2 crime=40.2
PB-15    Kasur              Punjab              SI= 32.9  pov=13.8 unemp= 4.2 lit=78.5 health=66.6 infl=12.3 crime=40.7

$ ./engine data/pakistan_districts_synthetic.csv corr poverty literacy
Pearson r(poverty, literacy) = -0.7347

$ ./engine data/pakistan_districts_synthetic.csv clusters 55
Crisis clusters (severity >= 55.0, BFS over proximity graph): 3
  cluster 0: 25 regions, mean SI 66.2 -> Karachi, Thatta, Jacobabad, Khairpur, Ghotki, Peshawar, Mardan, Swat, Kohat, Bannu, Dera Ismail Khan, Charsadda, ...
  cluster 1: 1 regions, mean SI 62.0 -> Umerkot
  cluster 2: 1 regions, mean SI 56.0 -> Abbottabad

$ ./engine data/pakistan_districts_synthetic.csv route IS-01 4
Resource routing from hub IS-01 (Islamabad): priority P = SI / (1 + dist/dmax)
 1. Peshawar           P= 63.9 SI= 70.3 dist=  151.1 km  path: Islamabad > Attock > Nowshera > Peshawar
 2. Nowshera           P= 59.2 SI= 63.5 dist=  108.7 km  path: Islamabad > Attock > Nowshera
 3. Zhob               P= 55.9 SI= 75.0 dist=  515.4 km  path: Islamabad > Attock > Kohat > Mianwali > Dera Ismail Khan > Zhob
 4. Abbottabad         P= 54.0 SI= 56.0 dist=   54.3 km  path: Islamabad > Abbottabad
```

## 6. Using real data

Create a CSV with this header and one row per region (no commas inside fields):

```
code,name,province,year,poverty,unemployment,literacy,healthcare,inflation,crime,lat,lon
```

Lines starting with `#` are ignored. Malformed rows (wrong field count, non-numeric or out-of-range values,
bad coordinates, duplicate codes) are **rejected and counted**, and the first few reasons are printed, never silently dropped.
Suitable sources are the [Pakistan Bureau of Statistics](https://www.pbs.gov.pk) and
[World Bank Open Data](https://data.worldbank.org); export the indicators you need and map them to these columns.

## 7. Testing

`make test` runs 20,100 checks, including randomised cross-checks of every structure against a brute-force
or `std::sort` oracle (the STL is used **only** in `tests/` as an independent oracle):

* hash table vs linear search, rehashing, update-on-duplicate, deletion;
* AVL invariants (BST order, cached heights, balance factor in {-1, 0, 1}) after inserts and removals, sorted-input
  worst case, range query vs full scan;
* heap order, Top-K vs full sort, min-heap; trie vs linear prefix scan; Merge/Quick/Insertion sort vs `std::sort`,
  stability of Merge Sort, Quickselect vs sorted array;
* BFS vs DFS vs union-find components, Dijkstra vs Bellman-Ford, a hand-checked shortest-path graph;
* variance on a large-offset dataset (numerical stability), Pearson on perfect and textbook cases, running median vs sort;
* CSV loader on malformed input. The suite also passes cleanly under AddressSanitizer and UBSanitizer.

## 8. Benchmark results (measured)

Run on the development machine with `g++ -O2`; synthetic data; full tables in
[`results/benchmark_results.md`](results/benchmark_results.md).

| Operation (per query) | n = 1,000 | n = 1,000,000 | Naive growth | Indexed growth |
|---|---|---|---|---|
| Lookup by code | naive 916 ns / indexed 15 ns | naive 565.9 us / indexed 182 ns (3,111x faster) | O(n) | O(1) |
| Range query (about 10 results) | naive 1.8 us / indexed 96 ns | naive 3.1 ms / indexed 2.3 us (1,361x faster) | O(n) | O(log n) |
| Top-10 crisis zones | naive 842 ns / indexed 87 ns | naive 727.9 us / indexed 89 ns (8,220x faster) | O(n) | O(1) in n |
| Prefix search | naive 1.4 us / indexed 92 ns | naive 2.5 ms / indexed 4.4 us (583x faster) | O(n) | O(L + s) |

Absolute times depend on the machine; the shape of the growth is the point. See the report for discussion.

## 9. Custom-implementation policy

`include/` and `src/` use no STL containers or algorithms: no `std::vector`, `std::map`, `std::unordered_map`,
`std::set`, `std::queue`, `std::stack`, `std::priority_queue`, `std::string`, `std::sort`, `std::nth_element`, `std::make_heap`.
Only C library facilities are used: `<cstdio>` (file/console I/O), `<cstdlib>` (`strtod`, `strtol`, `atoi`),
`<cmath>`, `<cstdint>`, and `<chrono>` (timing, benchmark only).

## 10. Known limitations

* Sample indicator values are synthetic (see the data note above).
* The graph is a k-nearest-neighbour proximity graph built in O(n^2); it suits hundreds or a few thousand regions, not 10^6.
* The data model is one snapshot per run (one row per region and year); multi-year series are not modelled.
* CSV fields cannot contain commas. Region names are assumed unique (the trie keeps one id per name).
* The AVL and heap are in memory only; there is no persistence.

## 11. References

1. T. H. Cormen, C. E. Leiserson, R. L. Rivest and C. Stein, *Introduction to Algorithms*, 4th ed., MIT Press, 2022.
2. R. Sedgewick and K. Wayne, *Algorithms*, 4th ed., Addison-Wesley, 2011.
3. D. E. Knuth, *The Art of Computer Programming, Vol. 3: Sorting and Searching*, 2nd ed., Addison-Wesley, 1998.
4. G. M. Adelson-Velsky and E. M. Landis, "An algorithm for the organization of information," *Doklady Akademii Nauk SSSR*, vol. 146, no. 2, pp. 263-266, 1962.
5. E. W. Dijkstra, "A note on two problems in connexion with graphs," *Numerische Mathematik*, vol. 1, no. 1, pp. 269-271, 1959.
6. Pakistan Bureau of Statistics, https://www.pbs.gov.pk
7. World Bank Open Data, https://data.worldbank.org
