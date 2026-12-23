// hashtable.hpp - separate-chaining hash table, string key -> int handle (module M2).
// Polynomial string hash, prime bucket counts, rehash when load factor > 0.75.
// search/insert/erase: best O(1), average O(1), worst O(n) (all keys collide). Space O(n + b).
#pragma once
#include "util.hpp"

namespace dsa {

class HashTable {
    struct Node { char key[CODE_LEN]; int val; Node* next; };
    Node** b_;
    int nb_, size_;
    static int nextPrime(int atLeast) {
        static const int P[] = {53, 97, 193, 389, 769, 1543, 3079, 6151, 12289, 24593, 49157, 98317,
                                196613, 393241, 786433, 1572869, 3145739, 6291469, 12582917};
        for (int i = 0; i < 19; ++i) if (P[i] >= atLeast) return P[i];
        return P[18];
    }
    static unsigned long long hashOf(const char* s) {
        unsigned long long h = 0;
        while (*s) h = h * 131ULL + (unsigned char)*s++;
        return h;
    }
    int idx(const char* k) const { return (int)(hashOf(k) % (unsigned long long)nb_); }
    void rehash(int newNb) {
        Node** nb = new Node*[newNb];
        for (int i = 0; i < newNb; ++i) nb[i] = nullptr;
        int old = nb_; nb_ = newNb;
        for (int i = 0; i < old; ++i) {
            Node* n = b_[i];
            while (n) { Node* nx = n->next; int j = idx(n->key); n->next = nb[j]; nb[j] = n; n = nx; }
        }
        delete[] b_; b_ = nb;
    }
public:
    explicit HashTable(int initial = 53) : b_(nullptr), nb_(nextPrime(initial)), size_(0) {
        b_ = new Node*[nb_];
        for (int i = 0; i < nb_; ++i) b_[i] = nullptr;
    }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable() { clear(); delete[] b_; }

    void clear() {
        for (int i = 0; i < nb_; ++i) {
            Node* n = b_[i];
            while (n) { Node* nx = n->next; delete n; n = nx; }
            b_[i] = nullptr;
        }
        size_ = 0;
    }
    // Returns true if a new key was inserted, false if an existing key was updated.
    bool insert(const char* key, int val) {
        int i = idx(key);
        for (Node* n = b_[i]; n; n = n->next)
            if (str_eq(n->key, key)) { n->val = val; return false; }
        if ((double)(size_ + 1) / nb_ > 0.75) { rehash(nextPrime(nb_ * 2)); i = idx(key); }
        Node* n = new Node; str_copy(n->key, key, CODE_LEN); n->val = val; n->next = b_[i]; b_[i] = n;
        ++size_;
        return true;
    }
    bool find(const char* key, int& out) const {
        for (Node* n = b_[idx(key)]; n; n = n->next)
            if (str_eq(n->key, key)) { out = n->val; return true; }
        return false;
    }
    bool contains(const char* key) const { int t; return find(key, t); }
    bool erase(const char* key) {
        int i = idx(key);
        Node* prev = nullptr;
        for (Node* n = b_[i]; n; prev = n, n = n->next)
            if (str_eq(n->key, key)) {
                if (prev) prev->next = n->next; else b_[i] = n->next;
                delete n; --size_; return true;
            }
        return false;
    }
    int size() const { return size_; }
    int buckets() const { return nb_; }
    double loadFactor() const { return (double)size_ / nb_; }
    int longestChain() const {
        int best = 0;
        for (int i = 0; i < nb_; ++i) { int c = 0; for (Node* n = b_[i]; n; n = n->next) ++c; if (c > best) best = c; }
        return best;
    }
};

}  // namespace dsa
