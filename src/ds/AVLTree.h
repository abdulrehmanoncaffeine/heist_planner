#pragma once
#include <cstddef>

template <class T> class AVLTree {
    struct Node { T key; int h; Node* l; Node* r; Node(const T& k) : key(k), h(1), l(NULL), r(NULL) {} };
    Node* root_; int n_;
    static int ht(Node* x) { if (x == NULL) return 0; return x->h; }
    static void upd(Node* x) { int a = ht(x->l), b = ht(x->r); if (a > b) x->h = a + 1; else x->h = b + 1; }
    static int bal(Node* x) { if (x == NULL) return 0; return ht(x->l) - ht(x->r); }
    static Node* rotR(Node* y) { Node* x = y->l; y->l = x->r; x->r = y; upd(y); upd(x); return x; }
    static Node* rotL(Node* x) { Node* y = x->r; x->r = y->l; y->l = x; upd(x); upd(y); return y; }
    static Node* ins(Node* x, const T& k) {
        if (x == NULL) return new Node(k);
        if (k < x->key) x->l = ins(x->l, k); else x->r = ins(x->r, k);
        upd(x); int b = bal(x);
        if (b > 1 && k < x->l->key) return rotR(x);
        if (b < -1 && !(k < x->r->key)) return rotL(x);
        if (b > 1) { x->l = rotL(x->l); return rotR(x); }
        if (b < -1) { x->r = rotR(x->r); return rotL(x); }
        return x;
    }
    static void kill(Node* x) { if (x == NULL) return; kill(x->l); kill(x->r); delete x; }
    static void fill(Node* x, T* out, int& i, int max, bool desc) {
        if (x == NULL || i >= max) return;
        if (desc) { fill(x->r, out, i, max, desc); if (i < max) out[i++] = x->key; fill(x->l, out, i, max, desc); }
        else { fill(x->l, out, i, max, desc); if (i < max) out[i++] = x->key; fill(x->r, out, i, max, desc); }
    }
public:
    AVLTree() : root_(NULL), n_(0) {}
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { clear(); }
    void insert(const T& k) { root_ = ins(root_, k); n_++; }
    int size() const { return n_; }
    int height() const { return ht(root_); }
    int toArray(T* out, int max, bool descending) const { int i = 0; fill(root_, out, i, max, descending); return i; }
    void clear() { kill(root_); root_ = NULL; n_ = 0; }
};