#pragma once
#include <string>
#include <cstddef>

template <class V> class HashMap {
    struct Node { std::string key; V val; Node* next; };
    Node** b_; int cap_, n_;
    static unsigned long long h(const std::string& s) {
        unsigned long long x = 5381;
        for (size_t i = 0; i < s.size(); i++) x = x * 33 + (unsigned char)s[i];
        return x;
    }
    Node* find(const std::string& k) const {
        int idx = (int)(h(k) % (unsigned long long)cap_);
        for (Node* c = b_[idx]; c != NULL; c = c->next) {
            if (c->key == k) return c;
        }
        return NULL;
    }
    void rehash() {
        int nc = cap_ * 2;
        Node** nb = new Node*[nc];
        for (int i = 0; i < nc; i++) nb[i] = NULL;
        for (int i = 0; i < cap_; i++) {
            Node* c = b_[i];
            while (c != NULL) {
                Node* nx = c->next;
                int k = (int)(h(c->key) % (unsigned long long)nc);
                c->next = nb[k]; nb[k] = c; c = nx;
            }
        }
        delete[] b_; b_ = nb; cap_ = nc;
    }
public:
    HashMap() : b_(NULL), cap_(16), n_(0) {
        b_ = new Node*[cap_];
        for (int i = 0; i < cap_; i++) b_[i] = NULL;
    }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;
    ~HashMap() { clear(); delete[] b_; }
    int size() const { return n_; }
    bool contains(const std::string& k) const { return find(k) != NULL; }
    bool get(const std::string& k, V& out) const {
        Node* c = find(k);
        if (c == NULL) return false;
        out = c->val; return true;
    }
    void put(const std::string& k, const V& v) {
        Node* c = find(k);
        if (c != NULL) { c->val = v; return; }
        if ((n_ + 1) * 4 > cap_ * 3) rehash();
        int idx = (int)(h(k) % (unsigned long long)cap_);
        b_[idx] = new Node{k, v, b_[idx]}; n_++;
    }
    bool remove(const std::string& k) {
        int idx = (int)(h(k) % (unsigned long long)cap_);
        Node* prev = NULL;
        for (Node* c = b_[idx]; c != NULL; prev = c, c = c->next) {
            if (c->key == k) {
                if (prev == NULL) b_[idx] = c->next; else prev->next = c->next;
                delete c; n_--; return true;
            }
        }
        return false;
    }
    int keys(std::string* out, int max) const {
        int m = 0;
        for (int i = 0; i < cap_ && m < max; i++) {
            for (Node* c = b_[i]; c != NULL && m < max; c = c->next) out[m++] = c->key;
        }
        return m;
    }
    void clear() {
        for (int i = 0; i < cap_; i++) {
            Node* c = b_[i];
            while (c != NULL) { Node* nx = c->next; delete c; c = nx; }
            b_[i] = NULL;
        }
        n_ = 0;
    }
};