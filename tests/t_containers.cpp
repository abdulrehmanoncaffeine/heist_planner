// Container tests (guide test 14). M1 owns the CircularList, MinHeap and MaxHeap sections.
// The M2 section checks M2's LinkedList, LinkedQueue and ArrayQueue as M1 uses them; M2 may extend or replace it.
// Teammates: append your own container checks below the marked line.
#include <iostream>
int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cout << "FAIL line " << __LINE__ << ": " << #c << std::endl; fails++; } } while (0)
#include "ds/CircularList.h"
#include "ds/MinHeap.h"
#include "ds/MaxHeap.h"
#include "ds/LinkedList.h"
#include "ds/LinkedQueue.h"
#include "ds/ArrayQueue.h"

struct IntKey
{
    int v;

    bool operator<(const IntKey& o) const
    {
        return v < o.v;
    }
};

// Deterministic shuffle helper so the heap tests need no random numbers. O(n)
static void fillShuffled(int* a, int n)
{
    for (int i = 0; i < n; i++)
        a[i] = (i * 7919) % n;
}

// Runs every container check and prints ALL PASSED or the failing lines.
int main()
{
    // ---- M1: CircularList
    {
        CircularList<int> c;
        c.push_back(10);
        c.push_back(20);
        c.push_back(30);
        CHECK(c.size() == 3);
        CHECK(c.at(0) == 10);
        CHECK(c.at(3) == 10);
        CHECK(c.at(-1) == 30);
        CHECK(c.at(4) == 20);
        CHECK(c.at(-3) == 10);
        c.clear();
        CHECK(c.size() == 0);
        c.push_back(5);
        CHECK(c.at(7) == 5);
    }
    // ---- M1: MinHeap
    {
        MinHeap<IntKey> h;
        int in[5] = {5, 1, 4, 2, 3};
        for (int i = 0; i < 5; i++)
            h.push(IntKey{in[i]});
        CHECK(h.size() == 5);
        CHECK(h.top().v == 1);
        for (int want = 1; want <= 5; want++)
            CHECK(h.pop().v == want);
        CHECK(h.empty());
    }
    {
        MinHeap<IntKey> h;
        int n = 10000;
        int* a = new int[n];
        fillShuffled(a, n);
        for (int i = 0; i < n; i++)
            h.push(IntKey{a[i]});
        bool ordered = true;
        int prev = -1;
        for (int i = 0; i < n; i++)
        {
            int v = h.pop().v;
            if (v < prev)
                ordered = false;
            prev = v;
        }
        CHECK(ordered);
        CHECK(h.empty());
        delete[] a;
    }
    // ---- M1: MaxHeap
    {
        MaxHeap<IntKey> h;
        int in[5] = {5, 1, 4, 2, 3};
        for (int i = 0; i < 5; i++)
            h.push(IntKey{in[i]});
        CHECK(h.top().v == 5);
        for (int want = 5; want >= 1; want--)
            CHECK(h.pop().v == want);
        CHECK(h.empty());
    }
    {
        MaxHeap<IntKey> h;
        int n = 10000;
        int* a = new int[n];
        fillShuffled(a, n);
        for (int i = 0; i < n; i++)
            h.push(IntKey{a[i]});
        bool ordered = true;
        int prev = n + 1;
        for (int i = 0; i < n; i++)
        {
            int v = h.pop().v;
            if (v > prev)
                ordered = false;
            prev = v;
        }
        CHECK(ordered);
        CHECK(h.empty());
        delete[] a;
    }
    // ---- M2 containers: LinkedList, LinkedQueue, ArrayQueue
    {
        LinkedList<int> l;
        l.push_back(2);
        l.push_back(3);
        l.push_front(1);
        CHECK(l.size() == 3 && l.head()->data == 1 && l.head()->next->next->data == 3);
        CHECK(l.remove(2));
        CHECK(!l.remove(99));
        CHECK(l.size() == 2);
        l.clear();
        CHECK(l.empty());
    }
    {
        LinkedQueue<int> q;
        q.enqueue(1);
        q.enqueue(2);
        q.enqueue(3);
        CHECK(q.front() == 1);
        CHECK(q.dequeue() == 1);
        CHECK(q.dequeue() == 2);
        q.enqueue(4);
        CHECK(q.dequeue() == 3);
        CHECK(q.dequeue() == 4);
        CHECK(q.empty());
        q.enqueue(7);
        CHECK(q.size() == 1);
        q.clear();
        CHECK(q.empty() && q.size() == 0);
    }
    {
        ArrayQueue<int> a(3);
        CHECK(a.capacity() == 3 && a.empty());
        CHECK(a.enqueue(1));
        CHECK(a.enqueue(2));
        CHECK(a.enqueue(3));
        CHECK(a.full());
        CHECK(!a.enqueue(4)); // false when full
        CHECK(a.dequeue() == 1);
        CHECK(a.enqueue(4));
        CHECK(a.front() == 2); // 4 wraps into slot 0
        CHECK(a.dequeue() == 2);
        CHECK(a.dequeue() == 3);
        CHECK(a.dequeue() == 4);
        CHECK(a.empty());
        a.enqueue(9);
        a.clear();
        CHECK(a.size() == 0);
    }
    // ---- append other members' container checks below this line ----
    if (fails == 0)
        std::cout << "ALL PASSED" << std::endl;
    return fails;
}
