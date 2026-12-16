
#pragma once
#include <stdexcept>
#include <cstddef>

template <class T>
struct QNode
{
    T data;
    QNode<T>* next;

    QNode(const T& value) : data(value), next(NULL) {}
};

template <class T>
class LinkedQueue
{
    QNode<T>* front_;
    QNode<T>* rear_;
    int n_;

public:
    LinkedQueue() : front_(NULL), rear_(NULL), n_(0) {}

    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    ~LinkedQueue()
    {
        clear();
    }

    bool empty() const
    {
        return n_ == 0;
    }

    int size() const
    {
        return n_;
    }

    void enqueue(const T& value)
    {
        QNode<T>* node = new QNode<T>(value);

        if (rear_ == NULL)
            front_ = rear_ = node;
        else
        {
            rear_->next = node;
            rear_ = node;
        }

        n_++;
    }

    T dequeue()
    {
        if (empty())
            throw std::out_of_range("Queue is empty");

        QNode<T>* temp = front_;
        T result = temp->data;

        front_ = front_->next;

        if (front_ == NULL)
            rear_ = NULL;

        delete temp;
        n_--;

        return result;
    }

    const T& front() const
    {
        if (empty())
            throw std::out_of_range("Queue is empty");

        return front_->data;
    }

    void clear()
    {
        while (front_ != NULL)
        {
            QNode<T>* temp = front_;
            front_ = front_->next;
            delete temp;
        }

        rear_ = NULL;
        n_ = 0;
    }
};
