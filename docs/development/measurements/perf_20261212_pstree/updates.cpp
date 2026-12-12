#include "blueberry/data-structure/persistent-segment-tree.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>
#include <vector>

int main(int argc, char** argv) {
  if (argc != 2) return 1;
  std::mt19937_64 rng(std::strtoull(argv[1], nullptr, 10));
  using U = std::uint64_t;
  constexpr int n = 65537;
  std::vector<U> initial(n);
  for (U& x : initial) x = rng();
  blueberry::PersistentSegmentTree tree(initial, std::plus<U>{}, U{});
  for (int i = 0; i < 100000; ++i) {
    int v = rng() % tree.versions();
    int p = rng() % n;
    tree.apply(v, p, rng());
  }
  U hash = 0;
  for (int i = 0; i < tree.versions(); ++i) hash = hash * 1000003 + tree.all_prod(i);
  std::printf("%llu\n", static_cast<unsigned long long>(hash));
}
