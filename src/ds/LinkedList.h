
#pragma once
#include <cstddef>

template <class T>
struct LNode
{
    T data;
    LNode* next;

    LNode(const T& d) : data(d), next(NULL) {}
};

template <class T>
class LinkedList
{
    LNode<T>* head_;
    LNode<T>* tail_;
    int n_;

public:
    LinkedList() : head_(NULL), tail_(NULL), n_(0) {}

    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    ~LinkedList()
    {
        clear();
    }

    LNode<T>* head() const
    {
        return head_;
    }

    int size() const
    {
        return n_;
    }

    bool empty() const
    {
        return n_ == 0;
    }

    void push_front(const T& v)
    {
        LNode<T>* x = new LNode<T>(v);
        x->next = head_;
        head_ = x;

        if (tail_ == NULL)
        {
            tail_ = x;
        }

        n_++;
    }

    void push_back(const T& v)
    {
        LNode<T>* x = new LNode<T>(v);

        if (tail_ == NULL)
        {
            head_ = tail_ = x;
        }
        else
        {
            tail_->next = x;
            tail_ = x;
        }

        n_++;
    }

    bool remove(const T& v)
    {
        LNode<T>* prev = NULL;
        LNode<T>* current = head_;

        while (current != NULL)
        {
            if (current->data == v)
            {
                if (prev == NULL)
                {
                    head_ = current->next;
                }
                else
                {
                    prev->next = current->next;
                }

                if (current == tail_)
                {
                    tail_ = prev;
                }

                delete current;
                n_--;
                return true;
            }

            prev = current;
            current = current->next;
        }

        return false;
    }

    void clear()
    {
        while (head_ != NULL)
        {
            LNode<T>* temp = head_;
            head_ = head_->next;
            delete temp;
        }

        tail_ = NULL;
        n_ = 0;
    }
};
