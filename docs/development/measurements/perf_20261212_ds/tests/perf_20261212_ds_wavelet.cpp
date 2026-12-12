#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
#include <limits>
#include <random>
#include <vector>
#include "blueberry/data-structure/wavelet-matrix.hpp"

using namespace std;

int main(int argc, char** argv) {
  mt19937 rng(argc > 1 ? strtoul(argv[1], nullptr, 10) : 20261212u);
  const int lo = numeric_limits<int>::min(), hi = numeric_limits<int>::max();
  for (int n : {0,1,63,64,65,127,128,129,191,192,193,255,256,257,4095,4096,4097}) {
    for (int mode = 0; mode < 4; ++mode) {
      vector<int> a(n);
      for (int i = 0; i < n; ++i) {
        if (mode == 0) a[i] = array{hi, 1, lo, 0}[(i / 64) % 4];
        if (mode == 1) a[i] = i;
        if (mode == 2) a[i] = i % 2 ? i : -i;
        if (mode == 3) a[i] = int(rng());
      }
      const blueberry::WaveletMatrix<int> wm(a);
      for (int i = 0; i < n; ++i) assert(wm.get(i) == a[i]);
      for (int i = 0; i < 120; ++i) {
        int l = i % 3 ? rng() % (n + 1) : 0, r = i % 2 ? rng() % (n + 1) : n;
        if (l > r) swap(l, r);
        vector<int> s(a.begin() + l, a.begin() + r);
        sort(s.begin(), s.end());
        assert(wm.range_freq(l, r, lo, hi) == lower_bound(s.begin(), s.end(), hi) - s.begin());
        if (s.empty()) continue;
        for (int k : {0, (r - l) / 2, r - l - 1}) {
          assert(wm.kth_smallest(l, r, k) == s[k]);
          assert(wm.count(l, r, s[k]) == count(s.begin(), s.end(), s[k]));
        }
      }
    }
  }
}
