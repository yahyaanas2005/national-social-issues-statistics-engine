// avl.hpp - self-balancing AVL tree keyed on (double key, int id) (module M3).
// insert/remove/search: O(log n) (height <= 1.44 log2(n+2)). Range query: O(log n + m). Space O(n).
#pragma once
#include "vector.hpp"

namespace dsa {

struct AvlKey {
    double k; int id;
};
inline bool avlLess(const AvlKey& a, const AvlKey& b) { return a.k < b.k || (a.k == b.k && a.id < b.id); }

class AVLTree {
    struct Node { AvlKey key; int h; Node* l; Node* r; };
    Node* root_;
    int size_;

    static int H(Node* n) { return n ? n->h : 0; }
    static void upd(Node* n) { int a = H(n->l), b = H(n->r); n->h = (a > b ? a : b) + 1; }
    static int bal(Node* n) { return n ? H(n->l) - H(n->r) : 0; }
    static Node* rotR(Node* y) { Node* x = y->l; y->l = x->r; x->r = y; upd(y); upd(x); return x; }
    static Node* rotL(Node* x) { Node* y = x->r; x->r = y->l; y->l = x; upd(x); upd(y); return y; }
    static Node* rebalance(Node* n) {
        upd(n);
        int b = bal(n);
        if (b > 1) { if (bal(n->l) < 0) n->l = rotL(n->l); return rotR(n); }
        if (b < -1) { if (bal(n->r) > 0) n->r = rotR(n->r); return rotL(n); }
        return n;
    }
    Node* ins(Node* n, const AvlKey& k, bool& added) {
        if (!n) { added = true; Node* t = new Node; t->key = k; t->h = 1; t->l = t->r = nullptr; return t; }
        if (avlLess(k, n->key)) n->l = ins(n->l, k, added);
        else if (avlLess(n->key, k)) n->r = ins(n->r, k, added);
        else return n;  // identical (key,id): ignore
        return rebalance(n);
    }
    static Node* minNode(Node* n) { while (n->l) n = n->l; return n; }
    Node* del(Node* n, const AvlKey& k, bool& removed) {
        if (!n) return nullptr;
        if (avlLess(k, n->key)) n->l = del(n->l, k, removed);
        else if (avlLess(n->key, k)) n->r = del(n->r, k, removed);
        else {
            removed = true;
            if (!n->l || !n->r) { Node* c = n->l ? n->l : n->r; delete n; return c; }
            Node* s = minNode(n->r);
            n->key = s->key;
            bool dummy = false;
            n->r = del(n->r, s->key, dummy);
        }
        return rebalance(n);
    }
    static void range(Node* n, double lo, double hi, Vector<int>& out) {
        if (!n) return;
        if (n->key.k > lo || (n->key.k == lo)) range(n->l, lo, hi, out);   // left may hold keys >= lo
        if (n->key.k >= lo && n->key.k <= hi) out.push_back(n->key.id);
        if (n->key.k < hi || (n->key.k == hi)) range(n->r, lo, hi, out);   // right may hold keys <= hi
    }
    static void inorder(Node* n, Vector<int>& out) {
        if (!n) return;
        inorder(n->l, out); out.push_back(n->key.id); inorder(n->r, out);
    }
    static void destroy(Node* n) { if (!n) return; destroy(n->l); destroy(n->r); delete n; }
    // Verifies BST order, cached heights and |balance| <= 1. Returns height or -1 if broken.
    static int check(Node* n, const AvlKey* lo, const AvlKey* hi) {
        if (!n) return 0;
        if (lo && !avlLess(*lo, n->key)) return -1;
        if (hi && !avlLess(n->key, *hi)) return -1;
        int a = check(n->l, lo, &n->key), b = check(n->r, &n->key, hi);
        if (a < 0 || b < 0) return -1;
        int d = a - b; if (d < -1 || d > 1) return -1;
        int h = (a > b ? a : b) + 1;
        return h == n->h ? h : -1;
    }
public:
    AVLTree() : root_(nullptr), size_(0) {}
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { destroy(root_); }

    void clear() { destroy(root_); root_ = nullptr; size_ = 0; }
    bool insert(double key, int id) { bool a = false; root_ = ins(root_, AvlKey{key, id}, a); if (a) ++size_; return a; }
    bool remove(double key, int id) { bool r = false; root_ = del(root_, AvlKey{key, id}, r); if (r) --size_; return r; }
    bool contains(double key, int id) const {
        AvlKey k{key, id};
        for (Node* n = root_; n;) {
            if (avlLess(k, n->key)) n = n->l; else if (avlLess(n->key, k)) n = n->r; else return true;
        }
        return false;
    }
    // Appends ids of all entries with lo <= key <= hi, in ascending key order.
    void rangeQuery(double lo, double hi, Vector<int>& out) const { range(root_, lo, hi, out); }
    void inorderIds(Vector<int>& out) const { inorder(root_, out); }
    int size() const { return size_; }
    int height() const { return H(root_); }
    bool isValid() const { return check(root_, nullptr, nullptr) >= 0; }
};

}  // namespace dsa
