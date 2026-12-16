// OWNER: M4. Checks for the containers M4 owns: DoublyList, ArrayStack and LinkedStack.
// Other members add their own container checks in their own functions and call them from main.
#include <iostream>

int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cout << "FAIL line " << __LINE__ << ": " << #c << std::endl; fails++; } } while (0)

#include "ds/DoublyList.h"
#include "ds/ArrayStack.h"
#include "ds/LinkedStack.h"

// Five items walked forwards from head() and backwards from tail(); at(i) and clear() checked too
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
    testDoublyList();
    testArrayStack();
    testLinkedStack();
    if (fails == 0) std::cout << "ALL PASSED" << std::endl;
    return fails;
}
