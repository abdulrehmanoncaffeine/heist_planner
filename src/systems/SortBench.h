#pragma once

struct SortStat { const char* name; long long comparisons; double ms; };
int runSortBench(int n, SortStat* out);