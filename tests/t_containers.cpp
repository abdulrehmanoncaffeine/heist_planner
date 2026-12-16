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
#include "ds/DoublyList.h"
#include "ds/ArrayStack.h"
#include "ds/LinkedStack.h"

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
// M4 containers: replay timeline and undo/navigation stacks
static void testDoublyList()
{
    DoublyList<int> l;
    CHECK(l.empty());
    CHECK(l.head() == NULL && l.tail() == NULL);
    for (int i = 1; i <= 5; i++) l.push_back(i * 10);
    CHECK(l.size() == 5);
    CHECK(!l.empty());
    CHECK(l.head()->prev == NULL);
    CHECK(l.tail()->next == NULL);

    DNode<int>* p = l.head(); // forwards
    for (int i = 0; i < 5; i++)
    {
        CHECK(p != NULL && p->data == (i + 1) * 10);
        if (p != NULL) p = p->next;
    }
    CHECK(p == NULL);

    p = l.tail(); // backwards
    for (int i = 4; i >= 0; i--)
    {
        CHECK(p != NULL && p->data == (i + 1) * 10);
        if (p != NULL) p = p->prev;
    }
    CHECK(p == NULL);

    CHECK(l.at(0) == 10 && l.at(2) == 30 && l.at(4) == 50);

    l.clear();
    CHECK(l.size() == 0);
    CHECK(l.empty());
    CHECK(l.head() == NULL && l.tail() == NULL);
    l.push_back(7);
    CHECK(l.size() == 1 && l.at(0) == 7 && l.head() == l.tail());
}

// Items come back in reverse order; push fails when full; top, size, empty and clear behave
static void testArrayStack()
{
    ArrayStack<int> s(8);
    CHECK(s.empty());
    for (int i = 1; i <= 5; i++) CHECK(s.push(i));
    CHECK(s.size() == 5);
    CHECK(s.top() == 5);
    CHECK(!s.empty());
    CHECK(!s.full());
    CHECK(s.pop() == 5);
    CHECK(s.pop() == 4);
    CHECK(s.top() == 3);
    CHECK(s.pop() == 3);
    CHECK(s.pop() == 2);
    CHECK(s.pop() == 1);
    CHECK(s.empty());
    CHECK(s.size() == 0);

    ArrayStack<int> small(3);
    CHECK(small.push(1));
    CHECK(small.push(2));
    CHECK(small.push(3));
    CHECK(small.full());
    CHECK(!small.push(4)); // full, so push refuses
    CHECK(small.size() == 3);
    CHECK(small.top() == 3);
    small.clear();
    CHECK(small.empty());
    CHECK(!small.full());
    CHECK(small.push(9) && small.top() == 9);

    ArrayStack<int> def;
    int ok = 0;
    for (int i = 0; i < 300; i++) if (def.push(i)) ok++;
    CHECK(ok == 256); // default capacity
    CHECK(def.full());
    CHECK(def.top() == 255);
}

// Items come back in reverse order; top, size, empty and clear behave
static void testLinkedStack()
{
    LinkedStack<int> s;
    CHECK(s.empty());
    CHECK(s.size() == 0);
    for (int i = 1; i <= 5; i++) s.push(i);
    CHECK(s.size() == 5);
    CHECK(s.top() == 5);
    CHECK(!s.empty());
    CHECK(s.pop() == 5);
    CHECK(s.pop() == 4);
    CHECK(s.top() == 3);
    CHECK(s.pop() == 3);
    CHECK(s.pop() == 2);
    CHECK(s.pop() == 1);
    CHECK(s.empty());
    CHECK(s.size() == 0);

    for (int i = 0; i < 100; i++) s.push(i);
    s.clear();
    CHECK(s.empty());
    CHECK(s.size() == 0);
    s.push(42);
    CHECK(s.top() == 42 && s.size() == 1);
}
int main()
{
    testDoublyList(); testArrayStack(); testLinkedStack();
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
