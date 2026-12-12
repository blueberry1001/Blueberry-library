#include <algorithm>
#include <ctime>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>
#include "blueberry/data-structure/wavelet-matrix.hpp"

using namespace std;
int main(int argc, char** argv) {
  if (argc != 5) return 1;
  int n = stoi(argv[1]), q = stoi(argv[2]), repeat = stoi(argv[3]);
  string mode = argv[4];
  mt19937 gen(20261212);
  vector<int> a(n);
  for (int i = 0; i < n; ++i) {
    if (mode == "rand") a[i] = int(gen());
    if (mode == "dense") a[i] = int(gen() % (2 * n));
    if (mode == "sorted") a[i] = i;
    if (mode == "equal") a[i] = -1;
    if (mode == "skew") a[i] = i % 100 ? 0 : int(gen());
    if (mode == "two") a[i] = gen() % 2 ? numeric_limits<int>::min() : numeric_limits<int>::max();
    if (mode == "dup") a[i] = int(gen() % 32) - 16;
    if (mode == "zigzag") a[i] = (i % 2 ? n - i / 2 : i / 2);
  }
  struct Query { int l, r, k, x, y; };
  vector<Query> queries(q);
  for (auto& [l, r, k, x, y] : queries) {
    l = gen() % n; r = gen() % n;
    if (l > r) swap(l, r);
    ++r;
    k = gen() % (r - l);
    x = a[gen() % n]; y = a[gen() % n];
    if (x > y) swap(x, y);
  }
  uint64_t sum = 0;
  double build = 0, kth = 0, freq = 0;
  for (int i = 0; i < repeat; ++i) {
    auto t = clock();
    blueberry::WaveletMatrix<int> wm(a);
    auto u = clock();
    for (auto [l,r,k,x,y] : queries) sum += wm.kth_smallest(l,r,k);
    auto v = clock();
    for (auto [l,r,k,x,y] : queries) sum += wm.range_freq(l,r,x,y);
    auto w = clock();
    sum += wm.get(i % n);
    build += (u - t) * 1e3 / CLOCKS_PER_SEC;
    kth += (v - u) * 1e3 / CLOCKS_PER_SEC;
    freq += (w - v) * 1e3 / CLOCKS_PER_SEC;
  }
  cout << sum << ' ' << build << ' ' << kth << ' ' << freq << '\n';
}
