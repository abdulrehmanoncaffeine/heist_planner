
#include <iostream>
#include <cassert>
#include <stdexcept>

#include "../src/ds/LinkedList.h"
#include "../src/ds/LinkedQueue.h"
#include "../src/ds/ArrayQueue.h"

using namespace std;

void testLinkedList()
{
    cout << "Testing LinkedList...\n";

    LinkedList<int> list;

    assert(list.empty());
    assert(list.size() == 0);

    list.push_back(10);
    list.push_back(20);
    list.push_front(5);

    assert(list.size() == 3);
    assert(list.head()->data == 5);

    assert(list.remove(5));   // Remove head
    assert(list.remove(20));  // Remove tail
    assert(!list.remove(99)); // Missing element

    assert(list.size() == 1);
    assert(list.head()->data == 10);

    list.clear();

    assert(list.empty());
    assert(list.size() == 0);

    cout << "LinkedList passed!\n\n";
}

void testLinkedQueue()
{
    cout << "Testing LinkedQueue...\n";

    LinkedQueue<int> q;

    assert(q.empty());

    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);

    assert(q.size() == 3);
    assert(q.front() == 10);

    assert(q.dequeue() == 10);
    assert(q.dequeue() == 20);
    assert(q.dequeue() == 30);

    assert(q.empty());

    bool exceptionCaught = false;

    try
    {
        q.dequeue();
    }
    catch (const out_of_range&)
    {
        exceptionCaught = true;
    }

    assert(exceptionCaught);

    cout << "LinkedQueue passed!\n\n";
}

void testArrayQueue()
{
    cout << "Testing ArrayQueue...\n";

    ArrayQueue<int> q(8);

    // Initial enqueue: 5 elements
    for (int i = 0; i < 5; i++)
        assert(q.enqueue(i));

    // Remove first 3 elements
    for (int i = 0; i < 3; i++)
        assert(q.dequeue() == i);

    // Enqueue 5 more: forces circular wraparound
    for (int i = 5; i < 10; i++)
        assert(q.enqueue(i));

    assert(q.size() == 7);
    assert(!q.empty());
    assert(!q.full());

    // Verify FIFO order after wraparound
    for (int i = 3; i < 10; i++)
        assert(q.dequeue() == i);

    assert(q.empty());

    // Test full capacity
    for (int i = 0; i < 8; i++)
        assert(q.enqueue(i));

    assert(q.full());
    assert(q.size() == 8);

    // Enqueue must fail when full
    assert(!q.enqueue(99));

    // Test front without removing
    assert(q.front() == 0);
    assert(q.size() == 8);

    q.clear();

    assert(q.empty());
    assert(!q.full());

    cout << "ArrayQueue passed!\n\n";
}

int main()
{
    testLinkedList();
    testLinkedQueue();
    testArrayQueue();

    cout << "============================\n";
    cout << "ALL CONTAINER TESTS PASSED!\n";
    cout << "============================\n";

    return 0;
}
