// engine.hpp - ties every structure together: record store (Vector), hash index, AVL range
// indexes, crisis max-heap, name trie and the regional graph.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "util.hpp"
#include "vector.hpp"
#include "hashtable.hpp"
#include "avl.hpp"
#include "heap.hpp"
#include "trie.hpp"
#include "graph.hpp"
#include "sorting.hpp"
#include "stats.hpp"

namespace dsa {

enum Indicator { IND_POVERTY = 0, IND_UNEMPLOYMENT, IND_LITERACY, IND_HEALTHCARE, IND_INFLATION, IND_CRIME, NUM_IND };
constexpr int IDX_SEVERITY = NUM_IND;  // index of the severity tree / key

static const char* const IND_NAMES[NUM_IND] = {"poverty", "unemployment", "literacy", "healthcare", "inflation", "crime"};
static const bool HIGHER_IS_WORSE[NUM_IND] = {true, true, false, false, true, true};
static const double DEFAULT_WEIGHTS[NUM_IND] = {0.25, 0.20, 0.15, 0.15, 0.15, 0.10};

struct Region {
    char code[CODE_LEN];
    char name[NAME_LEN];
    char province[PROV_LEN];
    int year;
    double ind[NUM_IND];
    double lat, lon;
    double severity;  // derived Severity Index in [0, 100]
};

struct LoadReport {
    int linesRead = 0, rowsOk = 0, rowsBad = 0, nErr = 0;
    char errors[6][112];
    void addError(int line, const char* msg) {
        ++rowsBad;
        if (nErr < 6) { std::snprintf(errors[nErr], sizeof(errors[nErr]), "line %d: %s", line, msg); ++nErr; }
    }
};

inline int indicatorByName(const char* s) {
    for (int i = 0; i < NUM_IND; ++i) if (str_eq(s, IND_NAMES[i])) return i;
    if (str_eq(s, "severity")) return IDX_SEVERITY;
    return -1;
}

class Engine {
public:
    Vector<Region> regions;
    HashTable byCode;
    AVLTree tree[NUM_IND + 1];          // one AVL per indicator + one for severity
    MaxHeap crisis;                     // persistent max-heap on severity
    Trie names;
    Graph graph;
    double weights[NUM_IND];
    double mins[NUM_IND], maxs[NUM_IND];

    Engine() { for (int i = 0; i < NUM_IND; ++i) { weights[i] = DEFAULT_WEIGHTS[i]; mins[i] = maxs[i] = 0; } }

    // ---- ingestion -------------------------------------------------------------------------
    // CSV columns: code,name,province,year,poverty,unemployment,literacy,healthcare,inflation,crime,lat,lon
    // Lines starting with '#' and blank lines are skipped; the header line is skipped.
    bool loadCsv(const char* path, LoadReport& rep) {
        FILE* f = std::fopen(path, "r");
        if (!f) return false;
        char line[512];
        bool headerSeen = false;
        while (std::fgets(line, sizeof line, f)) {
            ++rep.linesRead;
            int len = str_len(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ')) line[--len] = '\0';
            if (len == 0 || line[0] == '#') continue;
            if (!headerSeen) { headerSeen = true; if (str_cmp(line, "code") >= 0 && starts_with_ci(line, "code,")) continue; }
            char* fld[16]; int nf = 0; char* p = line; fld[nf++] = p;
            for (; *p; ++p) if (*p == ',' && nf < 16) { *p = '\0'; fld[nf++] = p + 1; }
            if (nf != 12) { rep.addError(rep.linesRead, "expected 12 comma-separated fields"); continue; }
            Region r; bool ok = true; char* end;
            if (str_len(fld[0]) == 0 || str_len(fld[0]) >= CODE_LEN) ok = false;
            if (!ok) { rep.addError(rep.linesRead, "missing or too long region code"); continue; }
            if (byCode.contains(fld[0])) { rep.addError(rep.linesRead, "duplicate region code"); continue; }
            str_copy(r.code, fld[0], CODE_LEN); str_copy(r.name, fld[1], NAME_LEN); str_copy(r.province, fld[2], PROV_LEN);
            r.year = (int)std::strtol(fld[3], &end, 10); if (end == fld[3] || *end) ok = false;
            for (int i = 0; i < NUM_IND && ok; ++i) {
                r.ind[i] = std::strtod(fld[4 + i], &end);
                if (end == fld[4 + i] || *end || r.ind[i] < 0 || r.ind[i] > 100000) ok = false;
            }
            if (!ok) { rep.addError(rep.linesRead, "non-numeric or out-of-range value"); continue; }
            r.lat = std::strtod(fld[10], &end); if (end == fld[10] || *end) ok = false;
            r.lon = std::strtod(fld[11], &end); if (end == fld[11] || *end) ok = false;
            if (!ok || r.lat < -90 || r.lat > 90 || r.lon < -180 || r.lon > 180) { rep.addError(rep.linesRead, "bad coordinates"); continue; }
            r.severity = 0;
            addRegionRaw(r);
            ++rep.rowsOk;
        }
        std::fclose(f);
        return true;
    }
    void addRegionRaw(const Region& r) { byCode.insert(r.code, regions.size()); regions.push_back(r); }

    // ---- derived data + indexes --------------------------------------------------------------
    void computeSeverity() {
        int n = regions.size();
        if (!n) return;
        for (int j = 0; j < NUM_IND; ++j) {
            double lo = regions[0].ind[j], hi = lo;
            for (int i = 1; i < n; ++i) { double v = regions[i].ind[j]; if (v < lo) lo = v; if (v > hi) hi = v; }
            mins[j] = lo; maxs[j] = hi;
        }
        for (int i = 0; i < n; ++i) {
            double s = 0;
            for (int j = 0; j < NUM_IND; ++j) {
                double span = maxs[j] - mins[j];
                double x = span > 0 ? (regions[i].ind[j] - mins[j]) / span : 0.0;
                double d = HIGHER_IS_WORSE[j] ? x : 1.0 - x;
                s += weights[j] * d;
            }
            regions[i].severity = 100.0 * s;
        }
    }
    void buildIndexes() {
        int n = regions.size();
        for (int t = 0; t <= NUM_IND; ++t) tree[t].clear();
        names.clear();
        Vector<ScoredItem> items; items.reserve(n);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < NUM_IND; ++j) tree[j].insert(regions[i].ind[j], i);
            tree[IDX_SEVERITY].insert(regions[i].severity, i);
            names.insert(regions[i].name, i);
            items.push_back(ScoredItem{regions[i].severity, i});
        }
        crisis.build(items.data(), n);
    }
    // Proximity graph: connect every region to its k nearest regions (haversine km). O(n^2); use for small n.
    void buildGraphKnn(int k) {
        int n = regions.size();
        graph.reset(n);
        Vector<double> bd; Vector<int> bi;
        for (int i = 0; i < n; ++i) {
            bd.clear(); bi.clear();
            for (int j = 0; j < n; ++j) {
                if (j == i) continue;
                double d = haversine_km(regions[i].lat, regions[i].lon, regions[j].lat, regions[j].lon);
                int pos = bd.size();
                if (pos < k) { bd.push_back(d); bi.push_back(j); }
                else if (d < bd[k - 1]) { pos = k - 1; bd[pos] = d; bi[pos] = j; }
                else continue;
                while (pos > 0 && bd[pos] < bd[pos - 1]) { swap_(bd[pos], bd[pos - 1]); swap_(bi[pos], bi[pos - 1]); --pos; }
            }
            for (int t = 0; t < bd.size(); ++t) if (!graph.hasEdge(i, bi[t])) graph.addEdge(i, bi[t], bd[t]);
        }
    }
    void buildAll(int knn = 4) { computeSeverity(); buildIndexes(); buildGraphKnn(knn); }

    // ---- queries -----------------------------------------------------------------------------
    int findCode(const char* code) const { int i; return byCode.find(code, i) ? i : -1; }
    void rangeQuery(int which, double lo, double hi, Vector<int>& out) const { tree[which].rangeQuery(lo, hi, out); }
    void topK(int k, Vector<ScoredItem>& out) const { crisis.topK(k, out); }
    void prefixSearch(const char* prefix, int limit, Vector<int>& out) { names.autocomplete(prefix, limit, out); }

    struct Cluster { int id; int size; double meanSeverity; };
    // Connected groups of adjacent regions whose severity >= tau (BFS). Sorted by size, then mean severity.
    int clusters(double tau, Vector<int>& comp, Vector<Cluster>& out) const {
        int n = regions.size();
        bool* active = new bool[n];
        for (int i = 0; i < n; ++i) active[i] = regions[i].severity >= tau;
        int c = graph.bfsComponents(active, comp);
        delete[] active;
        Vector<int> cnt(c, 0); Vector<double> sum(c, 0.0);
        for (int i = 0; i < n; ++i) if (comp[i] >= 0) { cnt[comp[i]]++; sum[comp[i]] += regions[i].severity; }
        out.clear();
        for (int i = 0; i < c; ++i) out.push_back(Cluster{i, cnt[i], sum[i] / cnt[i]});
        struct Cmp { bool operator()(const Cluster& a, const Cluster& b) const {
            if (a.size != b.size) return a.size > b.size;
            return a.meanSeverity > b.meanSeverity; } };
        mergeSort(out.data(), out.size(), Cmp());
        return c;
    }
    // Multi-criteria ranking (stable Merge Sort): severity desc, then poverty desc, then name asc.
    void rankAll(Vector<int>& order) const {
        int n = regions.size(); order.clear(); order.resize(n);
        for (int i = 0; i < n; ++i) order[i] = i;
        struct Cmp { const Vector<Region>* r;
            bool operator()(int a, int b) const {
                const Region& x = (*r)[a]; const Region& y = (*r)[b];
                if (x.severity != y.severity) return x.severity > y.severity;
                if (x.ind[IND_POVERTY] != y.ind[IND_POVERTY]) return x.ind[IND_POVERTY] > y.ind[IND_POVERTY];
                return str_cmp(x.name, y.name) < 0; } };
        mergeSort(order.data(), n, Cmp{&regions});
    }
    // Resource routing: shortest distances from hub; priority P = SI / (1 + dist/dmax).
    void routePriority(int hub, Vector<double>& dist, Vector<int>& parent, Vector<ScoredItem>& ranked) const {
        graph.dijkstra(hub, dist, parent);
        int n = regions.size(); double dmax = 0;
        for (int i = 0; i < n; ++i) if (dist[i] < 1e299 && dist[i] > dmax) dmax = dist[i];
        ranked.clear();
        for (int i = 0; i < n; ++i) {
            if (i == hub || dist[i] >= 1e299) continue;
            double p = regions[i].severity / (1.0 + (dmax > 0 ? dist[i] / dmax : 0.0));
            ranked.push_back(ScoredItem{p, i});
        }
        struct Cmp { bool operator()(const ScoredItem& a, const ScoredItem& b) const { return a.key > b.key; } };
        mergeSort(ranked.data(), ranked.size(), Cmp());
    }
    // Column of one indicator (or severity) as a plain array.
    void column(int which, Vector<double>& out) const {
        out.clear(); out.reserve(regions.size());
        for (int i = 0; i < regions.size(); ++i) out.push_back(which == IDX_SEVERITY ? regions[i].severity : regions[i].ind[which]);
    }
    int lowestSeverityRegion() const {
        int best = 0; for (int i = 1; i < regions.size(); ++i) if (regions[i].severity < regions[best].severity) best = i; return best;
    }
};

}  // namespace dsa
