// trie.hpp - prefix tree (module M5), case-insensitive. Children are kept in a sorted
// sibling list (first-child / next-sibling), so autocomplete results come out in
// lexicographic order and memory is O(total characters).
// insert/find: O(L * sigma) with sigma <= ~40 distinct symbols per node (O(L) for fixed alphabet).
// prefix enumeration: O(L + s) where s = characters in the matching subtree.
#pragma once
#include "util.hpp"
#include "vector.hpp"

namespace dsa {

class Trie {
    struct Node { char c; bool term; int id; Node* child; Node* sib; };
    Node* root_;
    int nodes_, words_;

    static Node* mk(char c) { Node* n = new Node; n->c = c; n->term = false; n->id = -1; n->child = n->sib = nullptr; return n; }
    // Find child with char c under p; if create, insert in sorted position.
    Node* step(Node* p, char c, bool create) {
        Node* prev = nullptr; Node* cur = p->child;
        while (cur && cur->c < c) { prev = cur; cur = cur->sib; }
        if (cur && cur->c == c) return cur;
        if (!create) return nullptr;
        Node* n = mk(c); ++nodes_;
        n->sib = cur;
        if (prev) prev->sib = n; else p->child = n;
        return n;
    }
    static void collect(Node* n, int limit, Vector<int>& out) {
        if (!n || out.size() >= limit) return;
        if (n->term) out.push_back(n->id);
        for (Node* c = n->child; c && out.size() < limit; c = c->sib) collect(c, limit, out);
    }
    static void destroy(Node* n) {
        while (n) { Node* nx = n->sib; destroy(n->child); delete n; n = nx; }
    }
public:
    Trie() : root_(mk(0)), nodes_(1), words_(0) {}
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;
    ~Trie() { destroy(root_); }

    void clear() { destroy(root_); root_ = mk(0); nodes_ = 1; words_ = 0; }
    void insert(const char* word, int id) {
        Node* p = root_;
        for (const char* s = word; *s; ++s) p = step(p, to_lower(*s), true);
        if (!p->term) ++words_;
        p->term = true; p->id = id;
    }
    bool find(const char* word, int& id) {
        Node* p = root_;
        for (const char* s = word; *s; ++s) { p = step(p, to_lower(*s), false); if (!p) return false; }
        if (!p->term) return false;
        id = p->id; return true;
    }
    // Appends ids of up to `limit` words that start with `prefix`, in lexicographic order.
    void autocomplete(const char* prefix, int limit, Vector<int>& out) {
        Node* p = root_;
        for (const char* s = prefix; *s; ++s) { p = step(p, to_lower(*s), false); if (!p) return; }
        int base = out.size();
        collect(p, base + limit, out);
    }
    int nodeCount() const { return nodes_; }
    int wordCount() const { return words_; }
};

}  // namespace dsa
