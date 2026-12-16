#pragma once
#include <cstddef>

// OWNER: M4. Unbounded stack of linked nodes, used for the screen navigation history.
// Complexity: push O(1), pop O(1), top O(1), empty O(1), size O(1), clear O(n). Space O(n).
// Why linked: no capacity limit, and push and pop both touch only the head node.

template <class T>
struct SNode
{
    T data;
    SNode* next; // the item below this one, NULL at the bottom

    SNode(const T& d, SNode* n) : data(d), next(n) {}
};

template <class T>
class LinkedStack
{
    SNode<T>* top_; // head of the list is the top of the stack
    int n_;

public:
    // Empty stack. O(1)
    LinkedStack() : top_(NULL), n_(0) {}

    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    // Frees every node. O(n)
    ~LinkedStack()
    {
        clear();
    }

    // Puts v on top. O(1)
    void push(const T& v)
    {
        top_ = new SNode<T>(v, top_); // new node points at the old top
        n_++;
    }

    // Removes and returns the top item. Caller must check empty() first. O(1)
    T pop()
    {
        SNode<T>* x = top_;
        T v = x->data;
        top_ = x->next;
        delete x;
        n_--;
        return v;
    }

    // The top item without removing it. Caller must check empty() first. O(1)
    const T& top() const
    {
        return top_->data;
    }

    // True when no items are stored. O(1)
    bool empty() const
    {
        return n_ == 0;
    }

    // Number of items stored. O(1)
    int size() const
    {
        return n_;
    }

    // Frees every node and leaves the stack empty. O(n)
    void clear()
    {
        while (top_ != NULL)
        {
            SNode<T>* x = top_;
            top_ = x->next;
            delete x;
        }
        n_ = 0;
    }
};
