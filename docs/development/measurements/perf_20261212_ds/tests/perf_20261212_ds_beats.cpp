#include "blueberry/data-structure/segment-tree-beats.hpp"
#include <algorithm>
#include <cassert>
#include <limits>
#include <vector>
#include <cstdlib>
#include <iostream>
#include <random>
using namespace std;
using ll = long long;
using Tree = blueberry::SegmentTreeBeats;
constexpr ll b = (1LL << 60) - 1;
int main(int argc, char** argv) {
  auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 20261212;
  mt19937_64 rng(seed);
  for (ll s : {-1, 1}) {
    vector<ll> a(33, s * b);
    for (int i = 9; i < 33; ++i) a[i] = -s * b + s * (i % 2);
    Tree t(a);
    if (s == 1) t.chmin(0, 33, -b + 2);
    else t.chmax(0, 33, b - 2);
    t.add(0, 33, s * (2 * b - 2));
    for (int i = 0; i < 33; ++i) assert(t.get(i) == s * (i < 9 ? b : b - 2 + i % 2));
    for (int i = 0; i < 200; ++i) {
      if (s == 1) t.chmin(0, 33, -b);
      else t.chmax(0, 33, b);
      t.add(0, 33, s * 2 * b);
    }
    t.set(32, -s * b);
    assert(t.prod(31, 33) == 0 && t.prod(0, 8) == s * 8 * b);
  }
  for (int n : {1, 2, 3, 7, 8, 9, 17, 32, 63, 64, 65, 127, 257}) {
    vector<ll> a(n);
    for (ll& x : a) x = rng() % 2 ? b : -b;
    Tree t(a);
    for (int step = 0; step < 4000; ++step) {
      int l = rng() % n, r = rng() % n;
      if (l > r) swap(l, r);
      ++r;
      if (rng() % 4 == 0) l = 0, r = n;
      ll x = rng() % 2 ? b : -b;
      if (rng() % 2) x = ll(rng() % (2 * b + 1)) - b;
      switch (rng() % 4) {
        case 0:
          t.chmin(l, r, x);
          for (int i = l; i < r; ++i) a[i] = min(a[i], x);
          break;
        case 1:
          t.chmax(l, r, x);
          for (int i = l; i < r; ++i) a[i] = max(a[i], x);
          break;
        case 2: {
          auto [lo, hi] = minmax_element(a.begin() + l, a.begin() + r);
          ll d = rng() % 2 ? b - *hi : -b - *lo;
          t.add(l, r, d);
          for (int i = l; i < r; ++i) a[i] += d;
          break;
        }
        case 3: t.set(l, x); a[l] = x; break;
      }
      if (step % 17) continue;
      auto [lo, hi] = minmax_element(a.begin() + l, a.begin() + r);
      __int128_t sum = 0;
      for (int i = l; i < r; ++i) sum += a[i];
      if (t.min(l, r) != *lo || t.max(l, r) != *hi ||
          (sum >= numeric_limits<ll>::min() && sum <= numeric_limits<ll>::max() && t.prod(l, r) != sum)) {
        cerr << "seed=" << seed << " n=" << n << " step=" << step << '\n';
        return 1;
      }
    }
    for (int i = 0; i < n; ++i) assert(t.get(i) == a[i]);
  }
}
