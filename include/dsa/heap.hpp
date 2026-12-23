// heap.hpp - binary heap (module M4). Less(a,b) == true means a has LOWER priority than b,
// so the top element is the "greatest" under Less (max-heap for operator<, min-heap for operator>).
// build (heapify): O(n). push/pop: O(log n). top: O(1).
// topK (non-destructive, auxiliary index heap): O(k log k) after the O(n) build.
#pragma once
#include "vector.hpp"

namespace dsa {

struct ScoredItem { double key; int id; };
struct ScoreLess    { bool operator()(const ScoredItem& a, const ScoredItem& b) const { return a.key < b.key; } };
struct ScoreGreater { bool operator()(const ScoredItem& a, const ScoredItem& b) const { return a.key > b.key; } };

template <class T, class Less>
class Heap {
    Vector<T> a_;
    Less less_;
    void siftUp(int i) {
        T x = a_[i];
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!less_(a_[p], x)) break;
            a_[i] = a_[p]; i = p;
        }
        a_[i] = x;
    }
    void siftDown(int i) {
        int n = a_.size();
        T x = a_[i];
        for (;;) {
            int c = 2 * i + 1;
            if (c >= n) break;
            if (c + 1 < n && less_(a_[c], a_[c + 1])) ++c;
            if (!less_(x, a_[c])) break;
            a_[i] = a_[c]; i = c;
        }
        a_[i] = x;
    }
public:
    Heap() : less_() {}
    explicit Heap(const Less& l) : less_(l) {}
    void push(const T& x) { a_.push_back(x); siftUp(a_.size() - 1); }
    const T& top() const { return a_[0]; }
    T pop() {
        T t = a_[0];
        a_[0] = a_[a_.size() - 1];
        a_.pop_back();
        if (a_.size() > 0) siftDown(0);
        return t;
    }
    // Bottom-up heap construction in O(n).
    void build(const T* arr, int n) {
        a_.clear(); a_.reserve(n);
        for (int i = 0; i < n; ++i) a_.push_back(arr[i]);
        for (int i = n / 2 - 1; i >= 0; --i) siftDown(i);
    }
    int size() const { return a_.size(); }
    bool empty() const { return a_.size() == 0; }
    void clear() { a_.clear(); }
    const T& at(int i) const { return a_[i]; }

    // Heap-order check (used by tests).
    bool isValid() const {
        for (int i = 1; i < a_.size(); ++i) if (less_(a_[(i - 1) / 2], a_[i])) return false;
        return true;
    }

    // Returns the k highest-priority elements in priority order without modifying the heap.
    void topK(int k, Vector<T>& out) const {
        struct IdxLess {
            const Vector<T>* a; Less l;
            bool operator()(int x, int y) const { return l((*a)[x], (*a)[y]); }
        };
        if (k > a_.size()) k = a_.size();
        if (k <= 0) return;
        Heap<int, IdxLess> aux(IdxLess{&a_, less_});
        aux.push(0);
        for (int i = 0; i < k; ++i) {
            int idx = aux.pop();
            out.push_back(a_[idx]);
            int c = 2 * idx + 1;
            if (c < a_.size()) aux.push(c);
            if (c + 1 < a_.size()) aux.push(c + 1);
        }
    }
};

typedef Heap<ScoredItem, ScoreLess> MaxHeap;
typedef Heap<ScoredItem, ScoreGreater> MinHeap;

}  // namespace dsa
