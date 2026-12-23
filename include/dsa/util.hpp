// util.hpp - small helpers: C-string functions, deterministic RNG, geo distance.
// No STL containers are used anywhere in include/ (core logic).
#pragma once
#include <cstdint>
#include <cmath>

namespace dsa {

constexpr int CODE_LEN = 16;  // region code buffer
constexpr int NAME_LEN = 48;  // region / district name buffer
constexpr int PROV_LEN = 24;  // province name buffer

inline int str_len(const char* s) { int n = 0; while (s[n]) ++n; return n; }

inline int str_cmp(const char* a, const char* b) {
    while (*a && *a == *b) { ++a; ++b; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}
inline bool str_eq(const char* a, const char* b) { return str_cmp(a, b) == 0; }

inline void str_copy(char* dst, const char* src, int cap) {
    int i = 0;
    for (; i < cap - 1 && src[i]; ++i) dst[i] = src[i];
    dst[i] = '\0';
}
inline char to_lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

// Case-insensitive prefix test.
inline bool starts_with_ci(const char* s, const char* prefix) {
    while (*prefix) {
        if (!*s || to_lower(*s) != to_lower(*prefix)) return false;
        ++s; ++prefix;
    }
    return true;
}

template <class T> inline void swap_(T& a, T& b) {
    T t = static_cast<T&&>(a); a = static_cast<T&&>(b); b = static_cast<T&&>(t);
}

// xorshift64* pseudo random generator (deterministic, seedable).
struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed = 88172645463325252ULL) : s(seed ? seed : 1) {}
    uint64_t next() {
        s ^= s >> 12; s ^= s << 25; s ^= s >> 27;
        return s * 2685821657736338717ULL;
    }
    double uniform() { return (double)(next() >> 11) * (1.0 / 9007199254740992.0); }  // [0,1)
    double range(double lo, double hi) { return lo + (hi - lo) * uniform(); }
    int below(int n) { return (int)(next() % (uint64_t)n); }
    // Approximate standard normal (sum of 12 uniforms).
    double gauss() { double a = 0; for (int i = 0; i < 12; ++i) a += uniform(); return a - 6.0; }
};

// Great-circle distance in kilometres.
inline double haversine_km(double lat1, double lon1, double lat2, double lon2) {
    const double R = 6371.0, D = 3.14159265358979323846 / 180.0;
    double dlat = (lat2 - lat1) * D, dlon = (lon2 - lon1) * D;
    double a = std::sin(dlat / 2) * std::sin(dlat / 2) +
               std::cos(lat1 * D) * std::cos(lat2 * D) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2.0 * R * std::asin(std::sqrt(a));
}

}  // namespace dsa
