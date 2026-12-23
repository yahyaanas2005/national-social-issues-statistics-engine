// test_all.cpp - unit tests + randomised cross-checks against brute force.
// The STL (<algorithm>) is used ONLY here, as an independent oracle; include/ never uses it.
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "../include/dsa/engine.hpp"
using namespace dsa;

static int g_pass = 0, g_fail = 0;
#define CHECK(cond) do { if (cond) ++g_pass; else { ++g_fail; std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
static bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) <= eps * (1 + std::fabs(a) + std::fabs(b)); }

static void testVector() {
    std::printf("Vector\n");
    Vector<int> v; for (int i = 0; i < 1000; ++i) v.push_back(i * 2);
    CHECK(v.size() == 1000 && v[999] == 1998 && v.back() == 1998);
    Vector<int> c(v); v[0] = 7; CHECK(c[0] == 0);           // deep copy
    v.pop_back(); CHECK(v.size() == 999);
    Vector<Vector<int> > vv(3); vv[1].push_back(5); vv[1].push_back(6); CHECK(vv[1].size() == 2 && vv[0].size() == 0);
}

static void testHash() {
    std::printf("HashTable\n");
    HashTable h; Rng r(1); char key[CODE_LEN];
    const int N = 20000; Vector<int> ids; 
    for (int i = 0; i < N; ++i) { std::snprintf(key, sizeof key, "K%07d", i); CHECK(h.insert(key, i * 3)); }
    CHECK(h.size() == N && h.loadFactor() <= 0.75);
    int out = -1; bool allFound = true;
    for (int i = 0; i < N; ++i) { std::snprintf(key, sizeof key, "K%07d", i); if (!h.find(key, out) || out != i * 3) allFound = false; }
    CHECK(allFound);
    CHECK(!h.find("nope", out));
    CHECK(!h.insert("K0000005", 99)); h.find("K0000005", out); CHECK(out == 99);   // update, not duplicate
    CHECK(h.size() == N);
    int erased = 0; for (int i = 0; i < N; i += 2) { std::snprintf(key, sizeof key, "K%07d", i); if (h.erase(key)) ++erased; }
    CHECK(erased == N / 2 && h.size() == N / 2);
    bool ok = true; for (int i = 0; i < N; ++i) { std::snprintf(key, sizeof key, "K%07d", i); if (h.contains(key) != (i % 2 == 1)) ok = false; }
    CHECK(ok);
    CHECK(h.longestChain() < 20);   // chains stay short with prime sizes + rehashing
}

static void testAvl() {
    std::printf("AVLTree\n");
    AVLTree t; Rng r(2); const int N = 5000;
    Vector<double> keys; for (int i = 0; i < N; ++i) { double k = (double)r.below(500) / 5.0; keys.push_back(k); t.insert(k, i); }   // many duplicate keys
    CHECK(t.size() == N && t.isValid());
    CHECK(t.height() <= (int)(1.45 * std::log2(N + 2)) + 1);
    // sorted insertion (worst case for plain BST) stays balanced
    AVLTree s; for (int i = 0; i < 10000; ++i) s.insert(i, i);
    CHECK(s.isValid() && s.height() <= 15);
    // range query vs brute force
    bool allOk = true;
    for (int q = 0; q < 200; ++q) {
        double a = r.range(0, 100), b = a + r.range(0, 20); Vector<int> got; t.rangeQuery(a, b, got);
        Vector<int> want; for (int i = 0; i < N; ++i) if (keys[i] >= a && keys[i] <= b) want.push_back(i);
        if (got.size() != want.size()) { allOk = false; break; }
        // ascending key order and same id set
        for (int i = 1; i < got.size(); ++i) if (keys[got[i]] < keys[got[i - 1]]) allOk = false;
        std::sort(got.data(), got.data() + got.size()); std::sort(want.data(), want.data() + want.size());
        for (int i = 0; i < got.size(); ++i) if (got[i] != want[i]) allOk = false;
    }
    CHECK(allOk);
    // removal keeps invariants
    int removed = 0; for (int i = 0; i < N; i += 3) if (t.remove(keys[i], i)) ++removed;
    CHECK(removed == (N + 2) / 3 && t.size() == N - removed && t.isValid());
    CHECK(!t.contains(keys[0], 0) && t.contains(keys[1], 1));
    CHECK(!t.remove(12345.0, 1));
    Vector<int> ord; t.inorderIds(ord); bool sorted = true;
    for (int i = 1; i < ord.size(); ++i) if (keys[ord[i]] < keys[ord[i - 1]]) sorted = false;
    CHECK(sorted && ord.size() == t.size());
}

static void testHeap() {
    std::printf("Heap\n");
    Rng r(3); const int N = 10000; Vector<ScoredItem> items;
    for (int i = 0; i < N; ++i) items.push_back(ScoredItem{r.range(0, 100), i});
    MaxHeap h; h.build(items.data(), N);
    CHECK(h.isValid() && h.size() == N);
    Vector<ScoredItem> top; h.topK(25, top);
    Vector<double> sorted; for (int i = 0; i < N; ++i) sorted.push_back(items[i].key);
    std::sort(sorted.data(), sorted.data() + N, [](double a, double b) { return a > b; });
    bool same = top.size() == 25; for (int i = 0; i < top.size(); ++i) if (top[i].key != sorted[i]) same = false;
    CHECK(same); CHECK(h.size() == N);                       // topK is non-destructive
    bool desc = true; double prev = 1e9;                      // pop returns descending order
    MaxHeap h2; for (int i = 0; i < N; ++i) h2.push(items[i]);
    CHECK(h2.isValid());
    for (int i = 0; i < N; ++i) { double k = h2.pop().key; if (k > prev) desc = false; prev = k; }
    CHECK(desc && h2.empty());
    MinHeap mh; for (int i = 0; i < 100; ++i) mh.push(items[i]);
    double m = 1e9; for (int i = 0; i < 100; ++i) if (items[i].key < m) m = items[i].key;
    CHECK(mh.top().key == m);
    Vector<ScoredItem> t0; h.topK(0, t0); CHECK(t0.size() == 0);
    Vector<ScoredItem> tAll; h.topK(N + 50, tAll); CHECK(tAll.size() == N);
}

static void testTrie() {
    std::printf("Trie\n");
    Trie t; const char* w[] = {"Lahore", "Larkana", "Lakki Marwat", "Karachi", "Kasur", "Kalat", "Kech", "Quetta"};
    for (int i = 0; i < 8; ++i) t.insert(w[i], i);
    int id = -1;
    CHECK(t.find("lahore", id) && id == 0); CHECK(t.find("KARACHI", id) && id == 3); CHECK(!t.find("Lah", id) && !t.find("Zhob", id));
    Vector<int> out; t.autocomplete("la", 10, out);
    CHECK(out.size() == 3 && out[0] == 0 && out[1] == 2 && out[2] == 1);   // lahore, lakki marwat, larkana (lexicographic)
    out.clear(); t.autocomplete("ka", 10, out); CHECK(out.size() == 3 && out[0] == 5 && out[1] == 3 && out[2] == 4);
    out.clear(); t.autocomplete("ka", 2, out); CHECK(out.size() == 2);
    out.clear(); t.autocomplete("x", 10, out); CHECK(out.size() == 0);
    out.clear(); t.autocomplete("", 100, out); CHECK(out.size() == 8);
    // randomised vs linear scan
    Rng r(4); const int N = 3000; Vector<char> buf(N * 12, 0);
    Trie big; for (int i = 0; i < N; ++i) { char* s = &buf[i * 12]; int L = 4 + r.below(6); for (int k = 0; k < L; ++k) s[k] = (char)('a' + r.below(6)); s[L] = 0; big.insert(s, i); }
    bool ok = true;
    for (int q = 0; q < 100; ++q) {
        char p[4]; int L = 1 + r.below(3); for (int k = 0; k < L; ++k) p[k] = (char)('a' + r.below(6)); p[L] = 0;
        Vector<int> got; big.autocomplete(p, N, got);
        // scan: count distinct words with the prefix (duplicates collapse because insert overwrites)
        Vector<int> want; for (int i = 0; i < N; ++i) if (starts_with_ci(&buf[i * 12], p)) {
            bool dup = false; for (int j = 0; j < N && !dup; ++j) if (j != i && str_eq(&buf[i * 12], &buf[j * 12]) && j > i) dup = true;
            if (!dup) want.push_back(i); }
        if (got.size() != want.size()) ok = false;
    }
    CHECK(ok);
}

static void testSorting() {
    std::printf("Sorting\n");
    Rng r(5);
    int sizes[] = {0, 1, 2, 3, 17, 100, 1000, 20000};
    for (int s = 0; s < 8; ++s) {
        int n = sizes[s]; Vector<double> a; for (int i = 0; i < n; ++i) a.push_back((double)r.below(50));   // heavy duplicates
        Vector<double> m(a), q(a), ins(a), want(a);
        std::sort(want.data(), want.data() + n);
        mergeSort(m.data(), n, DoubleLess()); quickSort(q.data(), n, DoubleLess());
        if (n <= 1000) insertionSort(ins.data(), n, DoubleLess());
        bool okm = true, okq = true, oki = true;
        for (int i = 0; i < n; ++i) { if (m[i] != want[i]) okm = false; if (q[i] != want[i]) okq = false; if (n <= 1000 && ins[i] != want[i]) oki = false; }
        CHECK(okm); CHECK(okq); CHECK(oki);
    }
    // already sorted / reverse sorted / all equal
    Vector<double> a; for (int i = 0; i < 5000; ++i) a.push_back(i);
    Vector<double> b(a), c(a); quickSort(b.data(), 5000, DoubleLess()); CHECK(b[0] == 0 && b[4999] == 4999);
    quickSort(c.data(), 5000, DoubleGreater()); CHECK(c[0] == 4999 && c[4999] == 0);
    Vector<double> eq(3000, 7.0); quickSort(eq.data(), 3000, DoubleLess()); mergeSort(eq.data(), 3000, DoubleLess()); CHECK(eq[0] == 7 && eq[2999] == 7);
    // merge sort is stable
    struct P { int key, order; };
    struct PL { bool operator()(const P& x, const P& y) const { return x.key < y.key; } };
    Vector<P> ps; for (int i = 0; i < 2000; ++i) ps.push_back(P{r.below(10), i});
    mergeSort(ps.data(), 2000, PL());
    bool stable = true; for (int i = 1; i < 2000; ++i) if (ps[i].key == ps[i - 1].key && ps[i].order < ps[i - 1].order) stable = false;
    CHECK(stable);
    // quickselect = k-th order statistic
    bool selOk = true;
    for (int t = 0; t < 50; ++t) {
        int n = 1 + r.below(500); Vector<double> x; for (int i = 0; i < n; ++i) x.push_back((double)r.below(100));
        Vector<double> srt(x); std::sort(srt.data(), srt.data() + n); int k = r.below(n);
        if (quickselect(x.data(), n, k, DoubleLess()) != srt[k]) selOk = false;
    }
    CHECK(selOk);
}

static void testStats() {
    std::printf("Stats\n");
    double x[] = {2, 4, 4, 4, 5, 5, 7, 9};
    CHECK(near(meanOf(x, 8), 5.0)); CHECK(near(varianceOf(x, 8), 32.0 / 7.0)); CHECK(near(stddevOf(x, 8), std::sqrt(32.0 / 7.0)));
    CHECK(near(medianOf(x, 8), 4.5));
    double odd[] = {9, 1, 5, 3, 7}; CHECK(near(medianOf(odd, 5), 5.0));
    double one[] = {42}; CHECK(near(medianOf(one, 1), 42.0));
    // numerical stability: large offset
    double big[] = {1e9 + 4, 1e9 + 7, 1e9 + 13, 1e9 + 16}; CHECK(near(varianceOf(big, 4), 30.0, 1e-6));
    // Pearson
    double a[] = {1, 2, 3, 4, 5}, b[] = {2, 4, 6, 8, 10}, c[] = {10, 8, 6, 4, 2}, d[] = {1, 2, 3, 4, 5};
    bool ok; CHECK(near(pearson(a, b, 5, &ok), 1.0) && ok); CHECK(near(pearson(a, c, 5, &ok), -1.0));
    double e[] = {5, 5, 5, 5, 5}; pearson(a, e, 5, &ok); CHECK(!ok);
    double p1[] = {43, 21, 25, 42, 57, 59}, p2[] = {99, 65, 79, 75, 87, 81};   // textbook example, r = 0.5298
    CHECK(near(pearson(p1, p2, 6), 0.529809, 1e-5));
    (void)d;
    // running median vs sort
    Rng r(6); RunningMedian rm; Vector<double> seen; bool rmOk = true;
    for (int i = 0; i < 2000; ++i) {
        double v = r.range(0, 1000); rm.add(v); seen.push_back(v);
        if (i % 37 == 0 && !near(rm.median(), medianOf(seen.data(), seen.size()))) rmOk = false;
    }
    CHECK(rmOk && rm.size() == 2000);
}

static void testGraph() {
    std::printf("Graph\n");
    Rng r(7);
    // random graph, compare BFS/DFS components with each other and with a union-find oracle
    const int N = 400; Graph g(N); Vector<int> uf(N); for (int i = 0; i < N; ++i) uf[i] = i;
    struct F { static int find(Vector<int>& u, int x) { while (u[x] != x) { u[x] = u[u[x]]; x = u[x]; } return x; } };
    for (int e = 0; e < 300; ++e) { int a = r.below(N), b = r.below(N); if (a != b) { g.addEdge(a, b, r.range(1, 10)); uf[F::find(uf, a)] = F::find(uf, b); } }
    Vector<int> cb, cd; int nb = g.bfsComponents(nullptr, cb), nd = g.dfsComponents(nullptr, cd);
    int roots = 0; for (int i = 0; i < N; ++i) if (F::find(uf, i) == i) ++roots;
    CHECK(nb == roots && nd == roots);
    bool same = true; for (int i = 0; i < N; ++i) for (int j = 0; j < N; j += 7) if ((cb[i] == cb[j]) != (cd[i] == cd[j]) || (cb[i] == cb[j]) != (F::find(uf, i) == F::find(uf, j))) same = false;
    CHECK(same);
    // active mask
    bool* act = new bool[N]; for (int i = 0; i < N; ++i) act[i] = (i % 2 == 0);
    Vector<int> cm; g.bfsComponents(act, cm); bool maskOk = true; for (int i = 0; i < N; ++i) if ((cm[i] == -1) != !act[i]) maskOk = false; delete[] act; CHECK(maskOk);
    // Dijkstra vs Bellman-Ford
    Vector<double> dist; Vector<int> par; g.dijkstra(0, dist, par);
    Vector<double> bf(N, 1e300); bf[0] = 0;
    for (int it = 0; it < N; ++it) { bool ch = false; for (int u = 0; u < N; ++u) if (bf[u] < 1e299) { const Vector<Edge>& a = g.neighbors(u); for (int i = 0; i < a.size(); ++i) if (bf[u] + a[i].w < bf[a[i].to] - 1e-12) { bf[a[i].to] = bf[u] + a[i].w; ch = true; } } if (!ch) break; }
    bool dOk = true; for (int i = 0; i < N; ++i) if (!near(dist[i], bf[i])) dOk = false;
    CHECK(dOk);
    // tiny hand-checked graph: 0-1 (1), 1-2 (2), 0-2 (5), 2-3 (1)  => d(3) = 4 via 0-1-2-3
    Graph h(4); h.addEdge(0, 1, 1); h.addEdge(1, 2, 2); h.addEdge(0, 2, 5); h.addEdge(2, 3, 1);
    h.dijkstra(0, dist, par); CHECK(near(dist[3], 4.0) && par[3] == 2 && par[2] == 1 && par[1] == 0);
    CHECK(h.E() == 4 && h.hasEdge(0, 2) && !h.hasEdge(0, 3));
}

static void testEngine() {
    std::printf("Engine + CSV\n");
    Engine e; LoadReport rep;
    CHECK(e.loadCsv("data/pakistan_districts_synthetic.csv", rep));
    CHECK(rep.rowsOk == 61 && rep.rowsBad == 0);
    e.buildAll(4);
    CHECK(e.regions.size() == 61);
    bool sevOk = true; for (int i = 0; i < 61; ++i) if (e.regions[i].severity < -1e-9 || e.regions[i].severity > 100 + 1e-9) sevOk = false; CHECK(sevOk);
    int i = e.findCode("PB-01"); CHECK(i >= 0 && str_eq(e.regions[i].name, "Lahore")); CHECK(e.findCode("XX-99") == -1);
    // top-K equals full sort
    Vector<ScoredItem> top; e.topK(10, top); Vector<double> sv; e.column(IDX_SEVERITY, sv);
    std::sort(sv.data(), sv.data() + sv.size(), [](double a, double b) { return a > b; });
    bool tk = true; for (int k = 0; k < 10; ++k) if (top[k].key != sv[k]) tk = false; CHECK(tk);
    // range on each indicator vs scan
    bool rg = true;
    for (int w = 0; w <= IDX_SEVERITY; ++w) {
        Vector<double> c; e.column(w, c); double lo = c[0] * 0.8, hi = c[0] * 1.3;
        Vector<int> got; e.rangeQuery(w, lo, hi, got); int cnt = 0; for (int k = 0; k < c.size(); ++k) if (c[k] >= lo && c[k] <= hi) ++cnt;
        if (got.size() != cnt) rg = false;
    }
    CHECK(rg);
    Vector<int> ids; e.prefixSearch("ka", 50, ids); CHECK(ids.size() >= 3);
    // ranking is non-increasing in severity
    Vector<int> ord; e.rankAll(ord); bool rk = true; for (int k = 1; k < ord.size(); ++k) if (e.regions[ord[k]].severity > e.regions[ord[k - 1]].severity) rk = false; CHECK(rk);
    // clusters partition the active set
    Vector<int> comp; Vector<Engine::Cluster> cl; e.clusters(55.0, comp, cl);
    int active = 0, inCl = 0; for (int k = 0; k < 61; ++k) if (e.regions[k].severity >= 55.0) ++active; for (int k = 0; k < cl.size(); ++k) inCl += cl[k].size; CHECK(active == inCl);
    // severity weights sum to one
    double ws = 0; for (int j = 0; j < NUM_IND; ++j) ws += e.weights[j]; CHECK(near(ws, 1.0));
    // malformed CSV handling
    FILE* f = std::fopen("/tmp/bad_test.csv", "w");
    std::fprintf(f, "code,name,province,year,poverty,unemployment,literacy,healthcare,inflation,crime,lat,lon\n"
                    "A-1,Alpha,P,2024,10,5,80,70,8,20,30.0,70.0\nA-1,Dup,P,2024,10,5,80,70,8,20,30.0,70.0\n"
                    "A-2,BadNum,P,2024,x,5,80,70,8,20,30.0,70.0\nA-3,Short,P,2024,10,5\nA-4,BadLat,P,2024,10,5,80,70,8,20,300.0,70.0\n"
                    "A-5,Beta,P,2024,20,6,70,60,9,30,31.0,71.0\n");
    std::fclose(f);
    Engine b; LoadReport r2; CHECK(b.loadCsv("/tmp/bad_test.csv", r2)); CHECK(r2.rowsOk == 2 && r2.rowsBad == 4);
    CHECK(!Engine().loadCsv("/nonexistent/file.csv", r2));
}

int main() {
    testVector(); testHash(); testAvl(); testHeap(); testTrie(); testSorting(); testStats(); testGraph(); testEngine();
    std::printf("\n%d checks passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
