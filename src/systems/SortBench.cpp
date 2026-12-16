#include "systems/SortBench.h"
#include "ds/Sorting.h"
#include <chrono>

struct LessInt { bool operator()(int a, int b) const { return a < b; } };

template <class Sorter> static void runOne(const char* name, Sorter sorter, const int* base, int n, SortStat& s) {
    int* a = new int[n]; for (int i = 0; i < n; i++) a[i] = base[i];
    auto t0 = std::chrono::steady_clock::now();
    long long c = sorter(a, n);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    s.name = name; s.comparisons = c; s.ms = ms; delete[] a;
}

int runSortBench(int n, SortStat* out) {
    if (n < 1 || out == NULL) return 0;
    int* base = new int[n]; long long x = 12345;
    for (int i = 0; i < n; i++) { x = (x * 1103515245LL + 12345LL) & 0x7fffffffLL; base[i] = (int)x; }
    runOne("Bubble",    [](int* a, int m) { return bubbleSort(a, m, LessInt()); },    base, n, out[0]);
    runOne("Insertion", [](int* a, int m) { return insertionSort(a, m, LessInt()); }, base, n, out[1]);
    runOne("Selection", [](int* a, int m) { return selectionSort(a, m, LessInt()); }, base, n, out[2]);
    runOne("Merge",     [](int* a, int m) { return mergeSort(a, m, LessInt()); },     base, n, out[3]);
    runOne("Quick",     [](int* a, int m) { return quickSort(a, m, LessInt()); },     base, n, out[4]);
    delete[] base; return 5;
}