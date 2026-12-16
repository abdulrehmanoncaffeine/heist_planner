
#pragma once

#include <stdexcept>
#include <cstddef>

template <class T>
class ArrayQueue
{
    T* data_;
    int capacity_;
    int front_;
    int rear_;
    int n_;

public:
    explicit ArrayQueue(int capacity = 8)
        : data_(NULL), capacity_(capacity),
          front_(0), rear_(0), n_(0)
    {
        if (capacity <= 0)
            throw std::invalid_argument("Queue capacity must be positive");

        data_ = new T[capacity_];
    }

    ArrayQueue(const ArrayQueue&) = delete;
    ArrayQueue& operator=(const ArrayQueue&) = delete;

    ~ArrayQueue()
    {
        delete[] data_;
    }

    bool empty() const
    {
        return n_ == 0;
    }

    bool full() const
    {
        return n_ == capacity_;
    }

    int size() const
    {
        return n_;
    }

    int capacity() const
    {
        return capacity_;
    }

    bool enqueue(const T& value)
    {
        if (full())
            return false;

        data_[rear_] = value;
        rear_ = (rear_ + 1) % capacity_;
        n_++;

        return true;
    }

    T dequeue()
    {
        if (empty())
            throw std::out_of_range("Queue is empty");

        T result = data_[front_];
        front_ = (front_ + 1) % capacity_;
        n_--;

        return result;
    }

    const T& front() const
    {
        if (empty())
            throw std::out_of_range("Queue is empty");

        return data_[front_];
    }

    void clear()
    {
        front_ = 0;
        rear_ = 0;
        n_ = 0;
    }
};
