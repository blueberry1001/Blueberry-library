#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <random>
#include <vector>
#include "blueberry/data-structure/weighted-wavelet-matrix.hpp"

using namespace std;

struct Weight {
  unsigned x = 0;
  Weight() = default;
  explicit Weight(unsigned value) : x(value) {}
  Weight(const Weight&) = default;
  Weight& operator=(const Weight&) = default;
  void operator+=(const Weight& other) { x += other.x; }
  Weight operator-(const Weight& other) const { return Weight(x - other.x); }
};

int main(int argc, char** argv) {
  mt19937 rng(argc > 1 ? strtoul(argv[1], nullptr, 10) : 20261212u);
  for (int n : {1, 63, 64, 65, 127, 128, 129, 512, 1025}) {
    for (int mode = 0; mode < 4; ++mode) {
      vector<int> a(n);
      vector<Weight> w(n);
      for (int i = 0; i < n; ++i) {
        if (mode == 0) a[i] = i / 64;
        if (mode == 1) a[i] = (i * 37) % 32;
        if (mode == 2) a[i] = i == n - 1 ? 1 : 0;
        if (mode == 3) a[i] = i ? 1 : 0;
        w[i].x = rng();
      }
      blueberry::WeightedWaveletMatrix<int, Weight> wm(a, w);
      auto original = wm;
      const unsigned before = original.sum(0, n).x;
      for (int j = 0; j < 2000; ++j) {
        int p = j % 2 ? rng() % n : n - 1;
        Weight delta(rng());
        w[p] += delta;
        wm.add(p, delta);
        int l = j % 3 ? rng() % (n + 1) : 0, r = j % 5 ? rng() % (n + 1) : n;
        if (l > r) swap(l, r);
        int low = a[rng() % n], high = a[rng() % n];
        if (low > high) swap(low, high);
        if (j % 2) ++high;
        unsigned all = 0, less = 0, slice = 0;
        for (int i = l; i < r; ++i) {
          all += w[i].x;
          if (a[i] < high) less += w[i].x;
          if (low <= a[i] && a[i] < high) slice += w[i].x;
        }
        assert(wm.sum(l, r).x == all);
        assert(wm.sum(l, r, high).x == less);
        assert(wm.sum(l, r, low, high).x == slice);
      }
      assert(original.sum(0, n).x == before);
    }
  }
}
