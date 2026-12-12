#include "blueberry/data-structure/sparse-table.hpp"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20261212;
  std::mt19937_64 gen(seed);
  using Pair = std::pair<int, int>;
  for (int n = 1; n <= 257; ++n) {
    std::vector<Pair> pairs(n);
    std::vector<bool> flags(n);
    for (int i = 0; i < n; ++i) {
      pairs[i] = {i, n - i};
      flags[i] = gen() % 37 == 0;
    }
    const blueberry::SparseTable endpoints(pairs, [](Pair a, Pair b) { return Pair{a.first, b.second}; });
    const blueberry::SparseTable any(flags, [](bool a, bool b) { return a || b; });
    pairs.clear();
    const auto copy = endpoints;
    if (copy.size() != n || any.size() != n) return 1;
    for (int l = 0; l < n; ++l) {
      bool expected = false;
      for (int r = l + 1; r <= n; ++r) {
        expected |= flags[r - 1];
        if (copy.product(l, r) != Pair{l, n - r + 1} || any.prod(l, r) != expected) {
          std::cerr << "seed=" << seed << " n=" << n << " l=" << l << " r=" << r << '\n';
          return 1;
        }
      }
    }
  }
}
