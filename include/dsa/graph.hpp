// graph.hpp - weighted undirected graph, adjacency lists (modules M6, M7, M8).
// Build O(V+E). BFS / DFS connected components: O(V+E). Dijkstra (binary min-heap): O((V+E) log V).
#pragma once
#include "vector.hpp"
#include "heap.hpp"

namespace dsa {

struct Edge { int to; double w; };

class Graph {
    Vector<Vector<Edge> > adj_;
    int e_;
    struct DItem { double d; int v; };
    struct DGreater { bool operator()(const DItem& a, const DItem& b) const { return a.d > b.d; } };
public:
    Graph(int n = 0) : adj_(n), e_(0) {}
    void reset(int n) { adj_ = Vector<Vector<Edge> >(n); e_ = 0; }
    int V() const { return adj_.size(); }
    int E() const { return e_; }
    const Vector<Edge>& neighbors(int u) const { return adj_[u]; }
    void addEdge(int u, int v, double w) { adj_[u].push_back(Edge{v, w}); adj_[v].push_back(Edge{u, w}); ++e_; }
    bool hasEdge(int u, int v) const {
        const Vector<Edge>& a = adj_[u];
        for (int i = 0; i < a.size(); ++i) if (a[i].to == v) return true;
        return false;
    }

    // Connected components with BFS. `active` may be null (all vertices) or a V-sized mask.
    // comp[v] = component id (0..count-1) or -1 if inactive. Returns the number of components.
    int bfsComponents(const bool* active, Vector<int>& comp) const {
        int n = V(); comp.clear(); comp.resize(n, -1);
        Vector<int> q; q.resize(n);
        int count = 0;
        for (int s = 0; s < n; ++s) {
            if (comp[s] != -1 || (active && !active[s])) continue;
            int head = 0, tail = 0; q[tail++] = s; comp[s] = count;
            while (head < tail) {
                int u = q[head++];
                const Vector<Edge>& a = adj_[u];
                for (int i = 0; i < a.size(); ++i) {
                    int v = a[i].to;
                    if (comp[v] == -1 && (!active || active[v])) { comp[v] = count; q[tail++] = v; }
                }
            }
            ++count;
        }
        return count;
    }
    // Same result via iterative DFS with an explicit stack.
    int dfsComponents(const bool* active, Vector<int>& comp) const {
        int n = V(); comp.clear(); comp.resize(n, -1);
        Vector<int> st; st.reserve(64);
        int count = 0;
        for (int s = 0; s < n; ++s) {
            if (comp[s] != -1 || (active && !active[s])) continue;
            st.clear(); st.push_back(s); comp[s] = count;
            while (!st.empty()) {
                int u = st.back(); st.pop_back();
                const Vector<Edge>& a = adj_[u];
                for (int i = 0; i < a.size(); ++i) {
                    int v = a[i].to;
                    if (comp[v] == -1 && (!active || active[v])) { comp[v] = count; st.push_back(v); }
                }
            }
            ++count;
        }
        return count;
    }
    // Single-source shortest paths (non-negative weights). dist[v] = 1e300 if unreachable.
    void dijkstra(int src, Vector<double>& dist, Vector<int>& parent) const {
        int n = V();
        dist.clear(); dist.resize(n, 1e300);
        parent.clear(); parent.resize(n, -1);
        Heap<DItem, DGreater> pq;
        dist[src] = 0; pq.push(DItem{0, src});
        while (!pq.empty()) {
            DItem t = pq.pop();
            if (t.d > dist[t.v]) continue;  // stale entry
            const Vector<Edge>& a = adj_[t.v];
            for (int i = 0; i < a.size(); ++i) {
                double nd = t.d + a[i].w;
                if (nd < dist[a[i].to]) { dist[a[i].to] = nd; parent[a[i].to] = t.v; pq.push(DItem{nd, a[i].to}); }
            }
        }
    }
};

}  // namespace dsa
