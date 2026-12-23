// main.cpp - command-line interface for the National Social Issues and Analytical Statistics Engine.
// Usage:  ./engine <data.csv> [command args...]      (no command -> interactive shell)
#include <cstdio>
#include <cstdlib>
#include "../include/dsa/engine.hpp"
using namespace dsa;

static void banner(FILE* o, const Engine& e) {
    std::fprintf(o, "National Social Issues and Analytical Statistics Engine  (%d regions)\n", e.regions.size());
}
static void printRegion(FILE* o, const Engine& e, int i) {
    const Region& r = e.regions[i];
    std::fprintf(o, "%-8s %-18s %-19s SI=%5.1f  pov=%4.1f unemp=%4.1f lit=%4.1f health=%4.1f infl=%4.1f crime=%4.1f\n",
                 r.code, r.name, r.province, r.severity, r.ind[0], r.ind[1], r.ind[2], r.ind[3], r.ind[4], r.ind[5]);
}
static void cmdHelp(FILE* o) {
    std::fprintf(o,
        "Commands:\n"
        "  get <code>                         O(1)  hash lookup of one region\n"
        "  range <indicator|severity> <lo> <hi>  O(log n + m) AVL range query (e.g. range unemployment 8 15)\n"
        "  top <k>                            Top-K crisis zones from the max-heap\n"
        "  search <prefix>                    trie autocomplete on region names\n"
        "  rank [n]                           multi-criteria ranking (Merge Sort)\n"
        "  stats <indicator|severity>         mean, median, variance, std dev, CV, min, max\n"
        "  corr <ind1> <ind2>                 Pearson correlation\n"
        "  clusters [tau]                     BFS crisis clusters (severity >= tau, default 55)\n"
        "  route [hubCode] [n]                Dijkstra resource routing (default hub: lowest severity)\n"
        "  report [file]                      full analytical report\n"
        "  help | quit\n"
        "Indicators: poverty unemployment literacy healthcare inflation crime severity\n");
}
static const char* nameOf(int w) { return w == IDX_SEVERITY ? "severity" : IND_NAMES[w]; }

static void cmdStats(FILE* o, const Engine& e, int w) {
    Vector<double> c; e.column(w, c); int n = c.size();
    Welford wf; double lo = c[0], hi = c[0];
    for (int i = 0; i < n; ++i) { wf.add(c[i]); if (c[i] < lo) lo = c[i]; if (c[i] > hi) hi = c[i]; }
    double mean = wf.m, med = medianOf(c.data(), n);
    std::fprintf(o, "%-12s n=%d mean=%.2f median=%.2f var=%.2f sd=%.2f CV=%.3f min=%.2f max=%.2f\n",
                 nameOf(w), n, mean, med, wf.variance(), wf.stddev(), mean != 0 ? wf.stddev() / mean : 0.0, lo, hi);
}
static void cmdTop(FILE* o, const Engine& e, int k) {
    Vector<ScoredItem> t; e.topK(k, t);
    std::fprintf(o, "Top %d crisis zones (max-heap):\n", t.size());
    for (int i = 0; i < t.size(); ++i) { std::fprintf(o, "%2d. ", i + 1); printRegion(o, e, t[i].id); }
}
static void cmdClusters(FILE* o, Engine& e, double tau) {
    Vector<int> comp; Vector<Engine::Cluster> cl; e.clusters(tau, comp, cl);
    std::fprintf(o, "Crisis clusters (severity >= %.1f, BFS over proximity graph): %d\n", tau, cl.size());
    for (int c = 0; c < cl.size() && c < 8; ++c) {
        std::fprintf(o, "  cluster %d: %d regions, mean SI %.1f -> ", cl[c].id, cl[c].size, cl[c].meanSeverity);
        int shown = 0;
        for (int i = 0; i < e.regions.size(); ++i) if (comp[i] == cl[c].id) { if (shown++) std::fprintf(o, ", "); if (shown > 12) { std::fprintf(o, "..."); break; } std::fprintf(o, "%s", e.regions[i].name); }
        std::fprintf(o, "\n");
    }
}
static void cmdRoute(FILE* o, Engine& e, int hub, int n) {
    Vector<double> dist; Vector<int> par; Vector<ScoredItem> rk; e.routePriority(hub, dist, par, rk);
    std::fprintf(o, "Resource routing from hub %s (%s): priority P = SI / (1 + dist/dmax)\n", e.regions[hub].code, e.regions[hub].name);
    for (int i = 0; i < rk.size() && i < n; ++i) {
        int v = rk[i].id; std::fprintf(o, "%2d. %-18s P=%5.1f SI=%5.1f dist=%7.1f km  path: ", i + 1, e.regions[v].name, rk[i].key, e.regions[v].severity, dist[v]);
        Vector<int> path; for (int x = v; x != -1; x = par[x]) path.push_back(x);
        for (int p = path.size() - 1; p >= 0; --p) std::fprintf(o, "%s%s", e.regions[path[p]].name, p ? " > " : "");
        std::fprintf(o, "\n");
    }
}
static void cmdReport(FILE* o, Engine& e) {
    banner(o, e);
    std::fprintf(o, "\n== Indicator statistics ==\n");
    for (int w = 0; w <= IDX_SEVERITY; ++w) cmdStats(o, e, w);
    std::fprintf(o, "\n== Correlation matrix (Pearson r) ==\n%12s", "");
    for (int j = 0; j < NUM_IND; ++j) std::fprintf(o, "%13s", IND_NAMES[j]);
    std::fprintf(o, "\n");
    Vector<double> a, b;
    for (int i = 0; i < NUM_IND; ++i) {
        std::fprintf(o, "%13s", IND_NAMES[i]); e.column(i, a);
        for (int j = 0; j < NUM_IND; ++j) { e.column(j, b); bool ok; double r = pearson(a.data(), b.data(), a.size(), &ok); std::fprintf(o, "%13.3f", r); }
        std::fprintf(o, "\n");
    }
    std::fprintf(o, "\n"); cmdTop(o, e, 10);
    std::fprintf(o, "\n"); cmdClusters(o, e, 55.0);
    std::fprintf(o, "\n"); cmdRoute(o, e, e.lowestSeverityRegion(), 10);
    std::fprintf(o, "\n== Province summary (mean severity) ==\n");
    Vector<double> sum; Vector<int> cnt;  // province names are few: tiny linear table
    char pn[16][PROV_LEN]; int np = 0;
    for (int i = 0; i < e.regions.size(); ++i) {
        int p = -1; for (int q = 0; q < np; ++q) if (str_eq(pn[q], e.regions[i].province)) p = q;
        if (p < 0 && np < 16) { str_copy(pn[np], e.regions[i].province, PROV_LEN); p = np++; sum.push_back(0); cnt.push_back(0); }
        if (p >= 0) { sum[p] += e.regions[i].severity; cnt[p]++; }
    }
    for (int q = 0; q < np; ++q) std::fprintf(o, "  %-20s regions=%2d  mean SI=%5.1f\n", pn[q], cnt[q], sum[q] / cnt[q]);
}

// Returns false on quit.
static bool run(Engine& e, char* line, FILE* o) {
    char* tok[8]; int nt = 0; char* p = line;
    while (*p && nt < 8) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') *p++ = '\0';
        if (!*p) break;
        tok[nt++] = p;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') ++p;
    }
    if (!nt) return true;
    const char* c = tok[0];
    if (str_eq(c, "quit") || str_eq(c, "exit")) return false;
    if (str_eq(c, "help")) { cmdHelp(o); return true; }
    if (str_eq(c, "get") && nt >= 2) {
        int i = e.findCode(tok[1]); if (i < 0) std::fprintf(o, "no region with code %s\n", tok[1]); else printRegion(o, e, i);
    } else if (str_eq(c, "range") && nt >= 4) {
        int w = indicatorByName(tok[1]); if (w < 0) { std::fprintf(o, "unknown indicator\n"); return true; }
        double lo = std::atof(tok[2]), hi = std::atof(tok[3]); Vector<int> ids; e.rangeQuery(w, lo, hi, ids);
        std::fprintf(o, "%d regions with %s in [%.2f, %.2f] (ascending):\n", ids.size(), nameOf(w), lo, hi);
        for (int i = 0; i < ids.size(); ++i) printRegion(o, e, ids[i]);
    } else if (str_eq(c, "top")) { cmdTop(o, e, nt >= 2 ? std::atoi(tok[1]) : 10);
    } else if (str_eq(c, "search") && nt >= 2) {
        Vector<int> ids; e.prefixSearch(tok[1], 50, ids); std::fprintf(o, "%d match(es) for prefix '%s':\n", ids.size(), tok[1]);
        for (int i = 0; i < ids.size(); ++i) printRegion(o, e, ids[i]);
    } else if (str_eq(c, "rank")) {
        Vector<int> ord; e.rankAll(ord); int n = nt >= 2 ? std::atoi(tok[1]) : 15; std::fprintf(o, "Ranking (severity, then poverty, then name):\n");
        for (int i = 0; i < ord.size() && i < n; ++i) { std::fprintf(o, "%2d. ", i + 1); printRegion(o, e, ord[i]); }
    } else if (str_eq(c, "stats") && nt >= 2) {
        int w = indicatorByName(tok[1]); if (w < 0) std::fprintf(o, "unknown indicator\n"); else cmdStats(o, e, w);
    } else if (str_eq(c, "corr") && nt >= 3) {
        int a = indicatorByName(tok[1]), b = indicatorByName(tok[2]);
        if (a < 0 || b < 0) { std::fprintf(o, "unknown indicator\n"); return true; }
        Vector<double> x, y; e.column(a, x); e.column(b, y); bool ok; double r = pearson(x.data(), y.data(), x.size(), &ok);
        if (ok) std::fprintf(o, "Pearson r(%s, %s) = %.4f\n", nameOf(a), nameOf(b), r); else std::fprintf(o, "undefined (zero variance)\n");
    } else if (str_eq(c, "clusters")) { cmdClusters(o, e, nt >= 2 ? std::atof(tok[1]) : 55.0);
    } else if (str_eq(c, "route")) {
        int hub = e.lowestSeverityRegion(); if (nt >= 2) { hub = e.findCode(tok[1]); if (hub < 0) { std::fprintf(o, "unknown hub code\n"); return true; } }
        cmdRoute(o, e, hub, nt >= 3 ? std::atoi(tok[2]) : 10);
    } else if (str_eq(c, "report")) {
        if (nt >= 2) { FILE* f = std::fopen(tok[1], "w"); if (!f) { std::fprintf(o, "cannot write %s\n", tok[1]); return true; } cmdReport(f, e); std::fclose(f); std::fprintf(o, "report written to %s\n", tok[1]); }
        else cmdReport(o, e);
    } else std::fprintf(o, "unknown or incomplete command (type 'help')\n");
    return true;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: %s <data.csv> [command args...]\n", argv[0]); return 1; }
    Engine e; LoadReport rep;
    if (!e.loadCsv(argv[1], rep)) { std::fprintf(stderr, "cannot open %s\n", argv[1]); return 1; }
    if (e.regions.size() == 0) { std::fprintf(stderr, "no valid rows loaded\n"); return 1; }
    e.buildAll(4);
    std::fprintf(stderr, "loaded %d rows OK, %d rejected\n", rep.rowsOk, rep.rowsBad);
    for (int i = 0; i < rep.nErr; ++i) std::fprintf(stderr, "  rejected %s\n", rep.errors[i]);
    if (argc >= 3) {
        char line[256]; int len = 0;
        for (int i = 2; i < argc; ++i) { if (i > 2 && len < 250) line[len++] = ' '; for (const char* s = argv[i]; *s && len < 250; ++s) line[len++] = *s; }
        line[len] = '\0';
        run(e, line, stdout); return 0;
    }
    banner(stdout, e); std::printf("Type 'help' for commands.\n");
    char line[256];
    for (;;) { std::printf("> "); std::fflush(stdout); if (!std::fgets(line, sizeof line, stdin)) break; if (!run(e, line, stdout)) break; }
    return 0;
}
