#pragma once
#include <cstddef>

// OWNER: M1. Circular singly linked list used for guard patrol loops.
// Complexity: push_back O(1), at(i) O(n), size O(1), clear O(n). Space O(n).
// Why circular: a patrol repeats forever, so "after the last room comes the first" is the structure itself.
template <class T>
class CircularList
{
    struct Node
    {
        T data;
        Node* next;
    };

    Node* tail_;
    int n_; // tail_->next is the head, so adding at the end needs no walk

public:
    // Empty list. O(1)
    CircularList() : tail_(NULL), n_(0) {}

    CircularList(const CircularList&) = delete;
    CircularList& operator=(const CircularList&) = delete;

    // Frees every node. O(n)
    ~CircularList()
    {
        clear();
    }

    // Adds a value after the current last node and makes it the new last node. O(1)
    void push_back(const T& v)
    {
        Node* x = new Node{v, NULL};
        if (tail_ == NULL)
        {
            x->next = x;
        }
        else
        {
            x->next = tail_->next;
            tail_->next = x;
        }
        tail_ = x;
        n_++;
    }

    // Number of nodes. O(1)
    int size() const
    {
        return n_;
    }

    // Value at index i; the index wraps around (negative allowed). Never call on an empty list. O(n)
    const T& at(int i) const
    {
        Node* c = tail_->next;
        i = ((i % n_) + n_) % n_;
        while (i > 0)
        {
            c = c->next;
            i--;
        }
        return c->data;
    }

    // Frees every node. O(n)
    void clear()
    {
        if (tail_ == NULL)
            return;
        Node* c = tail_->next;
        tail_->next = NULL;
        while (c != NULL)
        {
            Node* d = c->next;
            delete c;
            c = d;
        }
        tail_ = NULL;
        n_ = 0;
    }
};
