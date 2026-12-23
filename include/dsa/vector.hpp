// vector.hpp - custom dynamic array with doubling growth (module M1).
// push_back: O(1) amortised, O(n) on resize. Index access O(1). Space O(n).
#pragma once
namespace dsa {

template <class T>
class Vector {
    T* d_;
    int n_, cap_;
    void grow(int newCap) {
        T* nd = new T[newCap];
        for (int i = 0; i < n_; ++i) nd[i] = static_cast<T&&>(d_[i]);
        delete[] d_;
        d_ = nd; cap_ = newCap;
    }
public:
    Vector() : d_(nullptr), n_(0), cap_(0) {}
    explicit Vector(int n, const T& v = T()) : d_(nullptr), n_(0), cap_(0) { resize(n, v); }
    Vector(const Vector& o) : d_(nullptr), n_(0), cap_(0) {
        if (o.n_) { d_ = new T[o.n_]; cap_ = o.n_; for (int i = 0; i < o.n_; ++i) d_[i] = o.d_[i]; n_ = o.n_; }
    }
    Vector(Vector&& o) noexcept : d_(o.d_), n_(o.n_), cap_(o.cap_) { o.d_ = nullptr; o.n_ = o.cap_ = 0; }
    Vector& operator=(const Vector& o) {
        if (this == &o) return *this;
        delete[] d_; d_ = nullptr; n_ = cap_ = 0;
        if (o.n_) { d_ = new T[o.n_]; cap_ = o.n_; for (int i = 0; i < o.n_; ++i) d_[i] = o.d_[i]; n_ = o.n_; }
        return *this;
    }
    Vector& operator=(Vector&& o) noexcept {
        if (this == &o) return *this;
        delete[] d_; d_ = o.d_; n_ = o.n_; cap_ = o.cap_;
        o.d_ = nullptr; o.n_ = o.cap_ = 0;
        return *this;
    }
    ~Vector() { delete[] d_; }

    void reserve(int c) { if (c > cap_) grow(c); }
    void push_back(const T& v) { if (n_ == cap_) grow(cap_ ? cap_ * 2 : 8); d_[n_++] = v; }
    void pop_back() { --n_; }
    void resize(int n, const T& v = T()) {
        if (n > cap_) grow(n);
        for (int i = n_; i < n; ++i) d_[i] = v;
        n_ = n;
    }
    void clear() { n_ = 0; }
    T& operator[](int i) { return d_[i]; }
    const T& operator[](int i) const { return d_[i]; }
    T& back() { return d_[n_ - 1]; }
    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    T* data() { return d_; }
    const T* data() const { return d_; }
};

}  // namespace dsa
