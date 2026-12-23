// stats.hpp - statistical routines coded from the formulas in the proposal (module M10, M11).
#pragma once
#include <cmath>
#include "vector.hpp"
#include "heap.hpp"
#include "sorting.hpp"

namespace dsa {

inline double meanOf(const double* x, int n) {
    double s = 0; for (int i = 0; i < n; ++i) s += x[i];
    return n ? s / n : 0.0;
}

// Welford single-pass mean / sample variance.
struct Welford {
    long long n = 0; double m = 0, s = 0;
    void add(double x) { ++n; double d = x - m; m += d / n; s += d * (x - m); }
    double variance() const { return n > 1 ? s / (double)(n - 1) : 0.0; }
    double stddev() const { return std::sqrt(variance()); }
};
inline double varianceOf(const double* x, int n) { Welford w; for (int i = 0; i < n; ++i) w.add(x[i]); return w.variance(); }
inline double stddevOf(const double* x, int n) { return std::sqrt(varianceOf(x, n)); }

// Median via Quickselect on a copy: O(n) average.
inline double medianOf(const double* x, int n) {
    if (n == 0) return 0.0;
    Vector<double> c; c.reserve(n);
    for (int i = 0; i < n; ++i) c.push_back(x[i]);
    int k = n / 2;
    double hi = quickselect(c.data(), n, k, DoubleLess());
    if (n % 2 == 1) return hi;
    double lo = c[0];                       // after selection, c[0..k-1] <= c[k]
    for (int i = 1; i < k; ++i) if (c[i] > lo) lo = c[i];
    return 0.5 * (lo + hi);
}

// Dual-heap streaming median: insert O(log n), median O(1).
class RunningMedian {
    Heap<double, DoubleLess> lo_;     // max-heap of the smaller half
    Heap<double, DoubleGreater> hi_;  // min-heap of the larger half
public:
    void add(double x) {
        if (lo_.empty() || x <= lo_.top()) lo_.push(x); else hi_.push(x);
        if (lo_.size() > hi_.size() + 1) hi_.push(lo_.pop());
        else if (hi_.size() > lo_.size()) lo_.push(hi_.pop());
    }
    double median() const {
        if (lo_.empty()) return 0.0;
        if (lo_.size() > hi_.size()) return lo_.top();
        return 0.5 * (lo_.top() + hi_.top());
    }
    int size() const { return lo_.size() + hi_.size(); }
};

// One-pass Pearson correlation using co-moment updates. ok=false if a variance is zero or n < 2.
inline double pearson(const double* x, const double* y, int n, bool* ok = nullptr) {
    double mx = 0, my = 0, c = 0, sxx = 0, syy = 0;
    for (int i = 0; i < n; ++i) {
        double dx = x[i] - mx, dy = y[i] - my;
        mx += dx / (i + 1); my += dy / (i + 1);
        c += dx * (y[i] - my); sxx += dx * (x[i] - mx); syy += dy * (y[i] - my);
    }
    if (n < 2 || sxx <= 0 || syy <= 0) { if (ok) *ok = false; return 0.0; }
    if (ok) *ok = true;
    return c / std::sqrt(sxx * syy);
}

}  // namespace dsa
