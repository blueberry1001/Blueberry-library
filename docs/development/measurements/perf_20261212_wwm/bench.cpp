#include "blueberry/data-structure/weighted-wavelet-matrix.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

using I = long long;

struct Op {
  int p, l, r;
  I delta, lo, hi;
};

int main(int argc, char** argv) {
  if (argc != 6) return 1;
  const int n = std::atoi(argv[1]), q = std::atoi(argv[2]);
  const std::string shape = argv[3];
  const int gap = std::atoi(argv[4]), percent = std::atoi(argv[5]);
  if (n < 1 || q < 0 || gap < 1 || percent < 0 || percent > 100) return 1;
  std::mt19937_64 rng(1729);
  std::vector<I> a(n), w(n);
  for (int i = 0; i < n; ++i) {
    if (shape == "min") a[i] = i % gap ? 0 : i + 1;
    else if (shape == "max") a[i] = i % gap ? 0 : -i - 1;
    else if (shape == "middle") a[i] = i % gap ? 0 : ((i / gap) & 1 ? i + 1 : -i - 1);
    else if (shape == "shuffled") a[i] = rng() % gap ? 0 : i + 1;
    else if (shape == "binary") a[i] = i % gap ? 0 : 1;
    else if (shape == "ones") a[i] = i % gap ? 1 : 0;
    else if (shape == "sorted") a[i] = i;
    else if (shape == "equal") a[i] = 7;
    else if (shape == "narrow") a[i] = rng() % 32;
    else if (shape == "uniform") a[i] = std::bit_cast<I>(rng());
    else return 1;
    w[i] = int(rng() % 2001) - 1000;
  }
  std::vector<Op> ops(q);
  for (int j = 0; j < q; ++j) {
    auto& t = ops[j];
    if (j * 37 % 100 < percent) {
      t.p = int(rng() % n);
      t.delta = int(rng() % 21) - 10;
    } else {
      t.p = -1;
      t.l = rng() % n;
      t.r = rng() % n;
      if (t.l > t.r) std::swap(t.l, t.r);
      ++t.r;
      auto bound = [&]() -> I {
        if (shape == "uniform") return std::bit_cast<I>(rng());
        if (shape == "narrow") return rng() % 33;
        if (shape == "binary" || shape == "ones") return rng() % 3;
        return int(rng() % (2 * n + 1)) - n;
      };
      t.lo = bound();
      t.hi = bound();
      if (t.lo > t.hi) std::swap(t.lo, t.hi);
    }
  }
  auto expected = w;
  for (const auto& t : ops) if (t.p >= 0) expected[t.p] += t.delta;
  std::uint64_t checksum = 0;
  double total_build = 0, total_ops = 0;
  const int batch = std::max(1, 30000 / (n + q));
  for (int rep = 0; rep < batch; ++rep) {
    auto begin = std::clock();
    blueberry::WeightedWaveletMatrix<I> wm(a, w);
    auto built = std::clock();
    for (const auto& t : ops) {
      if (t.p >= 0) wm.add(t.p, t.delta);
      else checksum = checksum * 1000003 + wm.sum(t.l, t.r, t.lo, t.hi);
    }
    auto done = std::clock();
    if (begin == -1 || built == -1 || done == -1) return 2;
    total_build += built - begin;
    total_ops += done - built;
    for (int i = 0; i < n; i += std::max(1, n / 512)) {
      I v = wm.sum(i, i + 1);
      if (v != expected[i] || wm.sum(i, i + 1, a[i]) != 0) return 3;
      if (a[i] < std::numeric_limits<I>::max() && wm.sum(i, i + 1, a[i], a[i] + 1) != v) return 4;
      checksum = checksum * 1000003 + v;
    }
  }
  const double factor = 1000.0 / CLOCKS_PER_SEC / batch;
  std::cout << checksum << ' ' << total_build * factor << ' ' << total_ops * factor << '\n';
}
