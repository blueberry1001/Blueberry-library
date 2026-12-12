#include "blueberry/data-structure/segment-tree-beats.hpp"
#include <algorithm>
#include <vector>
#include <ctime>
#include <vector>
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
using namespace std;
struct Op { int t, l, r, x; };
int main(int argc, char** argv) {
  if (argc != 4) return 1;
  int n = stoi(argv[1]), q = stoi(argv[2]);
  string mode = argv[3];
  mt19937 rng(20261212);
  vector<long long> a(n);
  for (int i = 0; i < n; ++i) a[i] = mode == "ordered" ? i : int(rng() % 200000001) - 100000000;
  vector<Op> ops;
  for (int i = 0; i < q; ++i) {
    int l = rng() % n, r = rng() % n;
    if (l > r) swap(l, r);
    ++r;
    int t = rng() % 4, x = int(rng() % 200000001) - 100000000;
    if (t == 2) x /= 100;
    if (mode == "edge") {
      if (i % 3 != 1) l = 0;
      if (i % 3 != 0) r = n;
    }
    if (mode == "ordered") {
      t = i % 4;
      x = t == 0 ? n - i % n : t == 1 ? i % n : i % 7 - 3;
    }
    if (mode == "point") r = l + 1, t = 4 + i % 2;
    if (mode == "short") r = min(n, l + 1 + int(rng() % 16));
    if (mode == "add") t = 2 + i % 2;
    if (mode == "read") t = 3;
    ops.push_back({t, l, r, x});
  }
  auto start = clock();
  blueberry::SegmentTreeBeats tree(a);
  auto built = clock();
  unsigned long long hash = 0;
  for (auto [t, l, r, x] : ops) {
    if (t == 0) tree.chmin(l, r, x);
    if (t == 1) tree.chmax(l, r, x);
    if (t == 2) tree.add(l, r, x);
    if (t == 3) hash = hash * 31 + tree.prod(l, r);
    if (t == 4) tree.set(l, x);
    if (t == 5) hash = hash * 31 + tree.get(l);
  }
  hash ^= tree.all_prod();
  auto finish = clock();
  cout << (built - start) * 1e3 / CLOCKS_PER_SEC << ' ' << (finish - built) * 1e3 / CLOCKS_PER_SEC << ' ' << hash << '\n';
}
