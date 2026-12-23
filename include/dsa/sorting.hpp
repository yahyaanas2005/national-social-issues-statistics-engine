// sorting.hpp - hand-written sorting and selection (modules M9, M10).
//   mergeSort : stable, O(n log n) best/avg/worst, O(n) extra space
//   quickSort : median-of-three Hoare partition, O(n log n) best/avg, O(n^2) worst, O(log n) stack
//   insertionSort : O(n) best, O(n^2) avg/worst (baseline only)
//   quickselect : k-th smallest, O(n) best/avg, O(n^2) worst, O(1) extra space
// `less(a, b)` must be a strict weak ordering ("a comes before b").
#pragma once
#include "util.hpp"

namespace dsa {

template <class T, class Cmp>
void insertionSort(T* a, int n, Cmp less) {
    for (int i = 1; i < n; ++i) {
        T x = a[i]; int j = i - 1;
        while (j >= 0 && less(x, a[j])) { a[j + 1] = a[j]; --j; }
        a[j + 1] = x;
    }
}

template <class T, class Cmp>
void mergeRec(T* a, T* tmp, int lo, int hi, Cmp& less) {  // sorts a[lo, hi)
    if (hi - lo < 2) return;
    int mid = lo + (hi - lo) / 2;
    mergeRec(a, tmp, lo, mid, less);
    mergeRec(a, tmp, mid, hi, less);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) tmp[k++] = less(a[j], a[i]) ? a[j++] : a[i++];  // take left on ties: stable
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; ++k) a[k] = tmp[k];
}
template <class T, class Cmp>
void mergeSort(T* a, int n, Cmp less) {
    if (n < 2) return;
    T* tmp = new T[n];
    mergeRec(a, tmp, 0, n, less);
    delete[] tmp;
}

template <class T, class Cmp>
void medianOfThree(T* a, int lo, int mid, int hi, Cmp& less) {
    if (less(a[mid], a[lo])) swap_(a[mid], a[lo]);
    if (less(a[hi], a[lo])) swap_(a[hi], a[lo]);
    if (less(a[hi], a[mid])) swap_(a[hi], a[mid]);
}

template <class T, class Cmp>
void quickRec(T* a, int lo, int hi, Cmp& less) {  // sorts a[lo..hi] inclusive
    while (hi - lo > 16) {
        int mid = lo + (hi - lo) / 2;
        medianOfThree(a, lo, mid, hi, less);
        T pivot = a[mid];
        int i = lo, j = hi;
        while (i <= j) {
            while (less(a[i], pivot)) ++i;
            while (less(pivot, a[j])) --j;
            if (i <= j) { swap_(a[i], a[j]); ++i; --j; }
        }
        if (j - lo < hi - i) { quickRec(a, lo, j, less); lo = i; }   // recurse on the smaller side
        else { quickRec(a, i, hi, less); hi = j; }
    }
    for (int i = lo + 1; i <= hi; ++i) {  // insertion sort for small ranges
        T x = a[i]; int j = i - 1;
        while (j >= lo && less(x, a[j])) { a[j + 1] = a[j]; --j; }
        a[j + 1] = x;
    }
}
template <class T, class Cmp>
void quickSort(T* a, int n, Cmp less) { if (n > 1) quickRec(a, 0, n - 1, less); }

// Returns the k-th smallest element (0-based) and partially reorders a[0..n).
template <class T, class Cmp>
T quickselect(T* a, int n, int k, Cmp less) {
    int lo = 0, hi = n - 1;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        medianOfThree(a, lo, mid, hi, less);
        T pivot = a[mid];
        int i = lo, j = hi;
        while (i <= j) {
            while (less(a[i], pivot)) ++i;
            while (less(pivot, a[j])) --j;
            if (i <= j) { swap_(a[i], a[j]); ++i; --j; }
        }
        if (k <= j) hi = j;
        else if (k >= i) lo = i;
        else return a[k];
    }
    return a[k];
}

struct DoubleLess { bool operator()(double a, double b) const { return a < b; } };
struct DoubleGreater { bool operator()(double a, double b) const { return a > b; } };

}  // namespace dsa
