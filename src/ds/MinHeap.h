#pragma once
#include <cstddef>

// OWNER: M1. Binary min-heap stored in an array (children of i are 2i+1 and 2i+2).
// Complexity: push O(log n), pop O(log n), top O(1), size/empty O(1). Space O(n).
// NOT in the lab manuals: a heap is only an array plus index arithmetic; it is the frontier of Dijkstra.
// T needs a default constructor and operator< (smaller = higher priority).
template <class T>
class MinHeap
{
    T* a_;
    int n_, cap_;

    // Doubles the array when full. O(n)
    void grow()
    {
        cap_ *= 2;
        T* b = new T[cap_];
        for (int i = 0; i < n_; i++)
            b[i] = a_[i];
        delete[] a_;
        a_ = b;
    }

public:
    // Starts with room for 64 items. O(1)
    MinHeap() : a_(new T[64]), n_(0), cap_(64) {}

    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    // Frees the array. O(1)
    ~MinHeap()
    {
        delete[] a_;
    }

    // True when the heap holds nothing. O(1)
    bool empty() const
    {
        return n_ == 0;
    }

    // Number of items. O(1)
    int size() const
    {
        return n_;
    }

    // Forgets every item; the array is kept for reuse. O(1)
    void clear()
    {
        n_ = 0;
    }

    // The smallest item without removing it; never call on an empty heap. O(1)
    const T& top() const
    {
        return a_[0];
    }

    // Inserts v and sifts it up until its parent is not larger. O(log n)
    void push(const T& v)
    {
        if (n_ == cap_)
            grow();
        int i = n_++;
        while (i > 0 && v < a_[(i - 1) / 2])
        {
            a_[i] = a_[(i - 1) / 2];
            i = (i - 1) / 2;
        }
        a_[i] = v;
    }

    // Removes and returns the smallest value; the last value is sifted down from the root. O(log n)
    T pop()
    {
        T top = a_[0];
        T last = a_[--n_];
        int i = 0;
        while (2 * i + 1 < n_)
        {
            int c = 2 * i + 1;
            if (c + 1 < n_ && a_[c + 1] < a_[c])
                c++;
            if (!(a_[c] < last))
                break;
            a_[i] = a_[c];
            i = c;
        }
        a_[i] = last;
        return top;
    }
};
