#pragma once
#include <cstddef>

template <class T, class Less> long long bubbleSort(T* a, int n, Less less) {
    long long cmp = 0;
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            cmp++;
            if (less(a[j + 1], a[j])) { T t = a[j]; a[j] = a[j + 1]; a[j + 1] = t; swapped = true; }
        }
        if (!swapped) break;
    }
    return cmp;
}

template <class T, class Less> long long insertionSort(T* a, int n, Less less) {
    long long cmp = 0;
    for (int i = 1; i < n; i++) {
        T key = a[i]; int j = i - 1;
        while (j >= 0) {
            cmp++;
            if (less(key, a[j])) { a[j + 1] = a[j]; j--; }
            else { break; }
        }
        a[j + 1] = key;
    }
    return cmp;
}

template <class T, class Less> long long selectionSort(T* a, int n, Less less) {
    long long cmp = 0;
    for (int i = 0; i < n - 1; i++) {
        int m = i;
        for (int j = i + 1; j < n; j++) { cmp++; if (less(a[j], a[m])) m = j; }
        if (m != i) { T t = a[i]; a[i] = a[m]; a[m] = t; }
    }
    return cmp;
}

template <class T, class Less> void mergeRec(T* a, T* tmp, int lo, int hi, Less less, long long& cmp) {
    if (hi - lo < 2) return;
    int mid = lo + (hi - lo) / 2;
    mergeRec(a, tmp, lo, mid, less, cmp);
    mergeRec(a, tmp, mid, hi, less, cmp);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        cmp++;
        if (less(a[j], a[i])) tmp[k++] = a[j++];
        else tmp[k++] = a[i++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

template <class T, class Less> long long mergeSort(T* a, int n, Less less) {
    if (n < 2 || a == nullptr) return 0;
    T* tmp = new T[n];
    long long cmp = 0;
    mergeRec(a, tmp, 0, n, less, cmp);
    delete[] tmp;
    return cmp;
}

template <class T, class Less> void quickRec(T* a, int lo, int hi, Less less, long long& cmp) {
    if (lo >= hi) return;
    int mid = lo + (hi - lo) / 2;
    T t = a[mid]; a[mid] = a[hi]; a[hi] = t;
    int i = lo;
    for (int j = lo; j < hi; j++) {
        cmp++;
        if (less(a[j], a[hi])) { T s = a[i]; a[i] = a[j]; a[j] = s; i++; }
    }
    T u = a[i]; a[i] = a[hi]; a[hi] = u;
    quickRec(a, lo, i - 1, less, cmp);
    quickRec(a, i + 1, hi, less, cmp);
}

template <class T, class Less> long long quickSort(T* a, int n, Less less) {
    if (n < 2 || a == nullptr) return 0;
    long long cmp = 0;
    quickRec(a, 0, n - 1, less, cmp);
    return cmp;
}
