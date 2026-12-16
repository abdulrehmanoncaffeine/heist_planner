#pragma once
#include <cstddef>

// OWNER: M4. Doubly linked list for the replay timeline: each node knows its prev and next, so replay steps back one tick in O(1).
// Complexity: push_back O(1), size O(1), empty O(1), head O(1), tail O(1), at(i) O(n), clear O(n). Space O(n).

template <class T>
struct DNode
{
    T data;
    DNode* prev; // previous node, NULL at the head
    DNode* next; // next node, NULL at the tail

    DNode(const T& d) : data(d), prev(NULL), next(NULL) {}
};

template <class T>
class DoublyList
{
    DNode<T>* head_;
    DNode<T>* tail_;
    int n_;

public:
    // Empty list. O(1)
    DoublyList() : head_(NULL), tail_(NULL), n_(0) {}

    DoublyList(const DoublyList&) = delete;
    DoublyList& operator=(const DoublyList&) = delete;

    // Frees every node. O(n)
    ~DoublyList()
    {
        clear();
    }

    // First node, NULL when empty. O(1)
    DNode<T>* head() const
    {
        return head_;
    }

    // Last node, NULL when empty. O(1)
    DNode<T>* tail() const
    {
        return tail_;
    }

    // Number of nodes. O(1)
    int size() const
    {
        return n_;
    }

    // True when there are no nodes. O(1)
    bool empty() const
    {
        return n_ == 0;
    }

    // Adds v after the last node. O(1)
    void push_back(const T& v)
    {
        DNode<T>* x = new DNode<T>(v);
        x->prev = tail_; // link back to the old tail
        if (tail_ == NULL)
        {
            head_ = x; // first node is also the head
        }
        else
        {
            tail_->next = x;
        }
        tail_ = x;
        n_++;
    }

    // Value at index i, counting from 0 at the head. Caller must check 0 <= i < size(). O(n)
    const T& at(int i) const
    {
        DNode<T>* c = head_;
        while (i > 0)
        {
            c = c->next;
            i--;
        }
        return c->data;
    }

    // Frees every node and leaves the list empty. O(n)
    void clear()
    {
        DNode<T>* c = head_;
        while (c != NULL)
        {
            DNode<T>* d = c->next;
            delete c;
            c = d;
        }
        head_ = NULL;
        tail_ = NULL;
        n_ = 0;
    }
};
