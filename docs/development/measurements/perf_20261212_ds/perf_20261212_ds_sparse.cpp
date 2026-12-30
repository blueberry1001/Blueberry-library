#include <algorithm>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include <blueberry/data-structure/sparse-table.hpp>

int main() {
  std::mt19937_64 gen(20261212);
  for (int n : {127, 32769, 500000}) {
    std::vector<int> a(n);
    for (auto& x : a) x = gen() % 1000000000;
    const int q = std::max(n, 250000);
    std::vector<std::pair<int, int>> ranges(q);
    auto start = std::clock();
    blueberry::SparseTable table(a, [](int x, int y) { return std::min(x, y); });
    const auto built = std::clock();
    std::cout << n << ",build," << built - start << ",0\n";
    for (std::string kind : {"random", "short", "ends"}) {
      for (auto& [l, r] : ranges) {
        l = gen() % n;
        r = gen() % n;
        if (l > r) std::swap(l, r);
        ++r;
        if (kind == "short") r = std::min(n, l + 1 + int(gen() % 16));
        if (kind == "ends") {
          if (gen() & 1) l = 0;
          else r = n;
        }
      }
      std::uint64_t sum = 0;
      start = std::clock();
      for (auto [l, r] : ranges) sum += table.prod(l, r);
      const auto stop = std::clock();
      std::cout << n << ',' << kind << ',' << stop - start << ',' << sum << '\n';
    }
  }
}
