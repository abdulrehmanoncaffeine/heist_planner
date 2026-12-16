#pragma once
#include <cstddef>

// OWNER: M4. Fixed-capacity stack on a heap array, used for undo and redo of route edits.
// Complexity: push O(1), pop O(1), top O(1), empty O(1), full O(1), size O(1), clear O(1). Space O(capacity).
// Why fixed: push reports false when full, so the caller decides what to drop instead of the stack growing silently.

template <class T>
class ArrayStack
{
    T* a_;
    int cap_;
    int n_; // number of items; a_[n_ - 1] is the top

public:
    // Empty stack with room for capacity items (default 256). O(capacity)
    explicit ArrayStack(int capacity = 256) : a_(new T[capacity]), cap_(capacity), n_(0) {}

    ArrayStack(const ArrayStack&) = delete;
    ArrayStack& operator=(const ArrayStack&) = delete;

    // Frees the array. O(1)
    ~ArrayStack()
    {
        delete[] a_;
    }

    // Adds v on top. Returns false and changes nothing when full. O(1)
    bool push(const T& v)
    {
        if (n_ == cap_)
        {
            return false;
        }
        a_[n_] = v;
        n_++;
        return true;
    }

    // Removes and returns the top item. Caller must check empty() first. O(1)
    T pop()
    {
        n_--;
        return a_[n_];
    }

    // The top item without removing it. Caller must check empty() first. O(1)
    const T& top() const
    {
        return a_[n_ - 1];
    }

    // True when no items are stored. O(1)
    bool empty() const
    {
        return n_ == 0;
    }

    // True when no more items fit. O(1)
    bool full() const
    {
        return n_ == cap_;
    }

    // Number of items stored. O(1)
    int size() const
    {
        return n_;
    }

    // Forgets every item; the capacity stays. O(1)
    void clear()
    {
        n_ = 0;
    }
};
