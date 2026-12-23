// bench.cpp - empirical benchmark: naive linear/quadratic methods vs the custom indexed structures.
// Usage: ./run_bench [output_dir]   (writes benchmark_results.md and benchmark_results.csv)
// Data are synthetic (seeded RNG) so that sizes up to 10^6 records can be generated.
#include <cstdio>
#include <cmath>
#include <chrono>
#include "../include/dsa/engine.hpp"
using namespace dsa;

static const int NS = 4;
static const int SIZES[NS] = {1000, 10000, 100000, 1000000};
static volatile double g_sink = 0;

static double nowSec() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct Series { char group[56]; char method[56]; double v[NS]; };
static Series g_series[64]; static int g_ns = 0;
static int addSeries(const char* group, const char* method) {
    Series& s = g_series[g_ns]; str_copy(s.group, group, 56); str_copy(s.method, method, 56);
    for (int i = 0; i < NS; ++i) s.v[i] = -1;
    return g_ns++;
}
static void fmt(double sec, char* b, int cap) {
    if (sec < 0) std::snprintf(b, cap, "-");
    else if (sec < 1e-6) std::snprintf(b, cap, "%.0f ns", sec * 1e9);
    else if (sec < 1e-3) std::snprintf(b, cap, "%.2f us", sec * 1e6);
    else if (sec < 1.0) std::snprintf(b, cap, "%.2f ms", sec * 1e3);
    else std::snprintf(b, cap, "%.2f s", sec);
}
// slope of log10(time) vs log10(n) between the first and last measured sizes
static double slope(const Series& s) {
    int a = -1, b = -1; for (int i = 0; i < NS; ++i) if (s.v[i] > 0) { if (a < 0) a = i; b = i; }
    if (a < 0 || a == b) return NAN;
    return std::log10(s.v[b] / s.v[a]) / std::log10((double)SIZES[b] / SIZES[a]);
}
static void printGroup(FILE* o, const char* title, const char* unitNote, int first, int last, int naive, int indexed) {
    std::fprintf(o, "\n### %s\n\n%s\n\n| Method |", title, unitNote);
    for (int i = 0; i < NS; ++i) std::fprintf(o, " n = %d |", SIZES[i]);
    std::fprintf(o, " log-log slope |\n|---|");
    for (int i = 0; i < NS + 1; ++i) std::fprintf(o, "---|");
    std::fprintf(o, "\n");
    char b[32];
    for (int k = first; k <= last; ++k) {
        std::fprintf(o, "| %s |", g_series[k].method);
        for (int i = 0; i < NS; ++i) { fmt(g_series[k].v[i], b, 32); std::fprintf(o, " %s |", b); }
        double sl = slope(g_series[k]); if (sl != sl) std::fprintf(o, " - |\n"); else std::fprintf(o, " %.2f |\n", sl);
    }
    if (naive >= 0 && indexed >= 0) {
        std::fprintf(o, "| **Speed-up (naive / indexed)** |");
        for (int i = 0; i < NS; ++i) {
            if (g_series[naive].v[i] > 0 && g_series[indexed].v[i] > 0) std::fprintf(o, " **%.1fx** |", g_series[naive].v[i] / g_series[indexed].v[i]);
            else std::fprintf(o, " - |");
        }
        std::fprintf(o, " |\n");
    }
}

struct Data {
    int n;
    Vector<char> codes;   // n * CODE_LEN
    Vector<char> names;   // n * 12
    Vector<double> sev;   // severity in [0,100)
};
static void makeData(Data& d, int n, uint64_t seed) {
    Rng r(seed); d.n = n; d.codes.clear(); d.codes.resize(n * CODE_LEN, 0); d.names.clear(); d.names.resize(n * 12, 0); d.sev.clear(); d.sev.reserve(n);
    for (int i = 0; i < n; ++i) {
        std::snprintf(&d.codes[i * CODE_LEN], CODE_LEN, "R%07d", i);
        int L = 6 + r.below(5); for (int k = 0; k < L; ++k) d.names[i * 12 + k] = (char)('a' + r.below(26)); d.names[i * 12 + L] = 0;
        d.sev.push_back(r.range(0, 100));
    }
}

int main(int argc, char** argv) {
    const char* outDir = argc > 1 ? argv[1] : "results";
    int sLook[2], sRange[2], sRange2[2], sTop[4], sPre[2], sSort[3], sMed[2], sStream[2], sGraph[3], sBuild[4];
    sLook[0] = addSeries("lookup", "Naive: linear scan, O(n)"); sLook[1] = addSeries("lookup", "Hash table, O(1)");
    sRange[0] = addSeries("range", "Naive: full scan, O(n)"); sRange[1] = addSeries("range", "AVL range query, O(log n + m)");
    sRange2[0] = addSeries("range2", "Naive: full scan, O(n)"); sRange2[1] = addSeries("range2", "AVL range query, O(log n + m)");
    sTop[0] = addSeries("topk", "Naive A: copy + full Merge Sort, O(n log n)"); sTop[1] = addSeries("topk", "Naive B: one pass keeping best 10, O(n k)"); sTop[2] = addSeries("topk", "Max-heap Top-K, O(k log k) after build"); sTop[3] = addSeries("topk", "Max-heap build (heapify), O(n) one-off");
    sPre[0] = addSeries("prefix", "Naive: scan all names, O(n*L)"); sPre[1] = addSeries("prefix", "Trie prefix search, O(L + s)");
    sSort[0] = addSeries("sort", "Insertion sort, O(n^2)"); sSort[1] = addSeries("sort", "Merge Sort, O(n log n)"); sSort[2] = addSeries("sort", "Quick Sort (median-of-3), O(n log n) avg");
    sMed[0] = addSeries("median", "Naive: sort then pick middle, O(n log n)"); sMed[1] = addSeries("median", "Quickselect, O(n) average");
    sStream[0] = addSeries("stream", "Naive: re-sort after every arrival"); sStream[1] = addSeries("stream", "Dual-heap running median");
    sGraph[0] = addSeries("graph", "BFS components, O(V+E)"); sGraph[1] = addSeries("graph", "DFS components, O(V+E)"); sGraph[2] = addSeries("graph", "Dijkstra, O((V+E) log V)");
    sBuild[0] = addSeries("build", "Hash table build (n inserts)"); sBuild[1] = addSeries("build", "AVL tree build (n inserts)"); sBuild[2] = addSeries("build", "Trie build (n names)"); sBuild[3] = addSeries("build", "Heap build (heapify)");

    std::fprintf(stderr, "benchmark running (this takes about a minute)...\n");
    for (int si = 0; si < NS; ++si) {
        int n = SIZES[si]; std::fprintf(stderr, "  n = %d\n", n);
        Data d; makeData(d, n, 12345 + n);
        Rng q(777);
        double t0;

        // ---- build costs ----
        HashTable ht; t0 = nowSec(); for (int i = 0; i < n; ++i) ht.insert(&d.codes[i * CODE_LEN], i); g_series[sBuild[0]].v[si] = nowSec() - t0;
        AVLTree tree; t0 = nowSec(); for (int i = 0; i < n; ++i) tree.insert(d.sev[i], i); g_series[sBuild[1]].v[si] = nowSec() - t0;
        Trie trie; t0 = nowSec(); for (int i = 0; i < n; ++i) trie.insert(&d.names[i * 12], i); g_series[sBuild[2]].v[si] = nowSec() - t0;
        Vector<ScoredItem> items; items.reserve(n); for (int i = 0; i < n; ++i) items.push_back(ScoredItem{d.sev[i], i});
        MaxHeap heap; t0 = nowSec(); heap.build(items.data(), n); g_series[sBuild[3]].v[si] = nowSec() - t0;
        g_series[sTop[3]].v[si] = g_series[sBuild[3]].v[si];

        // ---- 1. lookup by region code ----
        { int Qh = 200000, Qn = n <= 10000 ? 2000 : (n == 100000 ? 200 : 20);
          Vector<int> keys; for (int i = 0; i < Qh; ++i) keys.push_back(q.below(n));
          long long chk = 0; t0 = nowSec();
          for (int i = 0; i < Qh; ++i) { int v = 0; ht.find(&d.codes[keys[i] * CODE_LEN], v); chk += v; }
          g_series[sLook[1]].v[si] = (nowSec() - t0) / Qh;
          t0 = nowSec();
          for (int i = 0; i < Qn; ++i) { const char* k = &d.codes[keys[i] * CODE_LEN]; for (int j = 0; j < n; ++j) if (str_eq(&d.codes[j * CODE_LEN], k)) { chk += j; break; } }
          g_series[sLook[0]].v[si] = (nowSec() - t0) / Qn; g_sink = (double)chk; }

        // ---- 2. range query, window width 0.1 on [0,100) (about 0.1% of records) ----
        { int Qa = 20000, Qn = n <= 10000 ? 2000 : (n == 100000 ? 200 : 20); long long chk = 0;
          Vector<double> los; for (int i = 0; i < Qa; ++i) los.push_back(q.range(0, 99.9));
          Vector<int> out; t0 = nowSec();
          for (int i = 0; i < Qa; ++i) { out.clear(); tree.rangeQuery(los[i], los[i] + 0.1, out); chk += out.size(); }
          g_series[sRange[1]].v[si] = (nowSec() - t0) / Qa;
          t0 = nowSec();
          for (int i = 0; i < Qn; ++i) { out.clear(); double lo = los[i], hi = lo + 0.1; for (int j = 0; j < n; ++j) if (d.sev[j] >= lo && d.sev[j] <= hi) out.push_back(j); chk += out.size(); }
          g_series[sRange[0]].v[si] = (nowSec() - t0) / Qn; g_sink = (double)chk; }

        // ---- 2b. range query returning about 10 records regardless of n (isolates the log n term) ----
        { int Qa = 50000, Qn = n <= 10000 ? 2000 : (n == 100000 ? 200 : 20); long long chk = 0; double w = 1000.0 / n;
          Vector<double> los; for (int i = 0; i < Qa; ++i) los.push_back(q.range(0, 100 - w));
          Vector<int> out; t0 = nowSec();
          for (int i = 0; i < Qa; ++i) { out.clear(); tree.rangeQuery(los[i], los[i] + w, out); chk += out.size(); }
          g_series[sRange2[1]].v[si] = (nowSec() - t0) / Qa;
          t0 = nowSec();
          for (int i = 0; i < Qn; ++i) { out.clear(); double lo = los[i], hi = lo + w; for (int j = 0; j < n; ++j) if (d.sev[j] >= lo && d.sev[j] <= hi) out.push_back(j); chk += out.size(); }
          g_series[sRange2[0]].v[si] = (nowSec() - t0) / Qn; g_sink = (double)chk; }

        // ---- 3. Top-K (K = 10) ----
        { int Qh = 20000, Qn = n <= 10000 ? 20 : (n == 100000 ? 5 : 2); double chk = 0; Vector<ScoredItem> out;
          t0 = nowSec(); for (int i = 0; i < Qh; ++i) { out.clear(); heap.topK(10, out); chk += out[0].key; }
          g_series[sTop[2]].v[si] = (nowSec() - t0) / Qh;
          struct Desc { bool operator()(const ScoredItem& a, const ScoredItem& b) const { return a.key > b.key; } };
          t0 = nowSec();
          for (int i = 0; i < Qn; ++i) { Vector<ScoredItem> c(items); mergeSort(c.data(), n, Desc()); chk += c[9].key; }
          g_series[sTop[0]].v[si] = (nowSec() - t0) / Qn;
          int Qs = n <= 10000 ? 2000 : (n == 100000 ? 200 : 20); t0 = nowSec();
          for (int i = 0; i < Qs; ++i) {
              double best[10]; int cnt = 0;
              for (int j = 0; j < n; ++j) {
                  double v = d.sev[j];
                  if (cnt < 10 || v > best[cnt - 1]) {
                      int pos = cnt < 10 ? cnt++ : 9;
                      while (pos > 0 && best[pos - 1] < v) { best[pos] = best[pos - 1]; --pos; }
                      best[pos] = v;
                  }
              }
              chk += best[0];
          }
          g_series[sTop[1]].v[si] = (nowSec() - t0) / Qs; g_sink = chk; }

        // ---- 4. prefix search (4-letter prefix of an existing name, all matches) ----
        { int Qt = 20000, Qn = n <= 10000 ? 2000 : (n == 100000 ? 200 : 20); long long chk = 0; Vector<int> out;
          Vector<char> pf(Qt * 5, 0); for (int i = 0; i < Qt; ++i) { int r = q.below(n); for (int k = 0; k < 4; ++k) pf[i * 5 + k] = d.names[r * 12 + k]; }
          t0 = nowSec(); for (int i = 0; i < Qt; ++i) { out.clear(); trie.autocomplete(&pf[i * 5], n, out); chk += out.size(); }
          g_series[sPre[1]].v[si] = (nowSec() - t0) / Qt;
          t0 = nowSec(); for (int i = 0; i < Qn; ++i) { out.clear(); for (int j = 0; j < n; ++j) if (starts_with_ci(&d.names[j * 12], &pf[i * 5])) out.push_back(j); chk += out.size(); }
          g_series[sPre[0]].v[si] = (nowSec() - t0) / Qn; g_sink = (double)chk; }

        // ---- 5. sorting random doubles ----
        { int reps = n <= 1000 ? 20 : (n <= 10000 ? 5 : (n <= 100000 ? 3 : 1));
          for (int m = 0; m < 3; ++m) {
              if (m == 0 && n > 100000) continue;
              double tot = 0;
              for (int rr = 0; rr < (m == 0 && n >= 100000 ? 1 : reps); ++rr) {
                  Vector<double> a(d.sev); t0 = nowSec();
                  if (m == 0) insertionSort(a.data(), n, DoubleLess()); else if (m == 1) mergeSort(a.data(), n, DoubleLess()); else quickSort(a.data(), n, DoubleLess());
                  tot += nowSec() - t0; g_sink = a[n / 2];
              }
              g_series[sSort[m]].v[si] = tot / (m == 0 && n >= 100000 ? 1 : reps);
          } }

        // ---- 6. one-off median ----
        { int reps = n <= 10000 ? 20 : (n == 100000 ? 5 : 3); double tot = 0, tot2 = 0;
          for (int rr = 0; rr < reps; ++rr) {
              Vector<double> a(d.sev); t0 = nowSec(); mergeSort(a.data(), n, DoubleLess()); g_sink = a[n / 2]; tot += nowSec() - t0;
              Vector<double> b(d.sev); t0 = nowSec(); g_sink = medianOf(b.data(), n); tot2 += nowSec() - t0;
          }
          g_series[sMed[0]].v[si] = tot / reps; g_series[sMed[1]].v[si] = tot2 / reps; }

        // ---- 7. streaming median (total time to process all n arrivals) ----
        { RunningMedian rm; t0 = nowSec(); for (int i = 0; i < n; ++i) { rm.add(d.sev[i]); } g_sink = rm.median(); g_series[sStream[1]].v[si] = nowSec() - t0;
          if (n <= 10000) {
              Vector<double> seen; double chk = 0; t0 = nowSec();
              for (int i = 0; i < n; ++i) { seen.push_back(d.sev[i]); Vector<double> c(seen); mergeSort(c.data(), c.size(), DoubleLess()); chk += c[c.size() / 2]; }
              g_series[sStream[0]].v[si] = nowSec() - t0; g_sink = chk;
          } }

        // ---- 8. graph algorithms on a side x side weighted grid (V = side^2, E ~ 2V) ----
        { int side = (int)std::sqrt((double)n); int V = side * side; Graph g(V); Rng gr(99);
          for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) { int u = y * side + x; if (x + 1 < side) g.addEdge(u, u + 1, gr.range(1, 10)); if (y + 1 < side) g.addEdge(u, u + side, gr.range(1, 10)); }
          Vector<int> comp; Vector<double> dist; Vector<int> par; int reps = n <= 10000 ? 20 : (n == 100000 ? 5 : 3);
          double a = 0, b = 0, c = 0;
          for (int rr = 0; rr < reps; ++rr) {
              t0 = nowSec(); g_sink = g.bfsComponents(nullptr, comp); a += nowSec() - t0;
              t0 = nowSec(); g_sink = g.dfsComponents(nullptr, comp); b += nowSec() - t0;
              t0 = nowSec(); g.dijkstra(0, dist, par); g_sink = dist[V - 1]; c += nowSec() - t0;
          }
          g_series[sGraph[0]].v[si] = a / reps; g_series[sGraph[1]].v[si] = b / reps; g_series[sGraph[2]].v[si] = c / reps; }
    }

    // ---------------- output ----------------
    char path[256]; FILE* outs[2]; outs[0] = stdout;
    std::snprintf(path, sizeof path, "%s/benchmark_results.md", outDir); outs[1] = std::fopen(path, "w");
    for (int oi = 0; oi < 2; ++oi) {
        FILE* o = outs[oi]; if (!o) continue;
        std::fprintf(o, "# Benchmark results\n\nSynthetic records (seeded RNG), compiled with `g++ -std=c++17 -O2`. Times are per operation unless stated; each cell is the mean of the repetitions described in `bench/bench.cpp`.\n");
        printGroup(o, "1. Lookup by region code", "Time per query. Naive = linear scan comparing codes; indexed = chained hash table.", sLook[0], sLook[1], sLook[0], sLook[1]);
        printGroup(o, "2. Range query (window of width 0.1 on a 0-100 key, about 0.1% of records)", "Time per query. The AVL result is also returned in sorted key order; the scan result is unordered.", sRange[0], sRange[1], sRange[0], sRange[1]);
        printGroup(o, "2b. Range query returning about 10 records at every n", "Time per query. The result size is fixed, so the AVL cost should grow only like log n.", sRange2[0], sRange2[1], sRange2[0], sRange2[1]);
        printGroup(o, "3. Top-K crisis zones (K = 10)", "Time per request. Naive A sorts a fresh copy each time; Naive B is a stronger baseline (one pass keeping the best 10). The max-heap is built once (last row) and each request then costs O(k log k). Speed-up is measured against Naive B.", sTop[0], sTop[3], sTop[1], sTop[2]);
        printGroup(o, "4. Prefix search (4-letter prefix, all matches returned)", "Time per query.", sPre[0], sPre[1], sPre[0], sPre[1]);
        printGroup(o, "5. Sorting n random values", "Total time to sort. Insertion sort is skipped at n = 1,000,000 (it would take minutes).", sSort[0], sSort[2], sSort[0], sSort[1]);
        printGroup(o, "6. One-off median", "Total time for one median of n values.", sMed[0], sMed[1], sMed[0], sMed[1]);
        printGroup(o, "7. Streaming median", "Total time to process all n arrivals and keep the median current. The naive method is skipped above n = 10,000.", sStream[0], sStream[1], sStream[0], sStream[1]);
        printGroup(o, "8. Graph algorithms on a weighted grid graph (V = floor(sqrt(n))^2)", "Total time for one full run. Near-linear growth confirms O(V+E) and O((V+E) log V).", sGraph[0], sGraph[2], -1, -1);
        printGroup(o, "9. One-off build cost of each index", "Total time to build the index over n records.", sBuild[0], sBuild[3], -1, -1);
        std::fprintf(o, "\nSlope guide: log-log slope of time against n between the smallest and largest n measured. About 0 = constant, about 1 = linear, about 2 = quadratic, between 0 and 0.3 = logarithmic-like growth.\n");
    }
    if (outs[1]) std::fclose(outs[1]);
    std::snprintf(path, sizeof path, "%s/benchmark_results.csv", outDir); FILE* c = std::fopen(path, "w");
    if (c) { std::fprintf(c, "group,method,n,seconds\n"); for (int k = 0; k < g_ns; ++k) for (int i = 0; i < NS; ++i) if (g_series[k].v[i] >= 0) std::fprintf(c, "%s,\"%s\",%d,%.9g\n", g_series[k].group, g_series[k].method, SIZES[i], g_series[k].v[i]); std::fclose(c); }
    return 0;
}
