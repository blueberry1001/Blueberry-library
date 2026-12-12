#include "blueberry/data-structure/fenwick-tree.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>

using blueberry::FenwickTree;

struct Trace {
  int id;
  static inline std::vector<std::pair<int, int>> calls;
  explicit Trace(int i) : id(i) {}
  Trace(const Trace&) = default;
  Trace(Trace&&) = delete;
  Trace& operator=(const Trace&) = delete;
  Trace& operator=(Trace&&) = delete;
  void operator+=(const Trace& rhs) { calls.emplace_back(id, rhs.id); }
};

int main() {
  constexpr int count = 5 * 4096 + 3;
  std::vector<Trace> entries;
  std::vector<std::pair<int, int>> expected;
  std::vector<double> a;
  constexpr double pattern[] = {1e25, 1, -1e25, 3, -0.5, 1e-17, 7};
  for (int i = 0; i < count; ++i) {
    entries.emplace_back(i);
    a.push_back(pattern[i % 7]);
    if (int p = i | (i + 1); p < count) expected.emplace_back(p, i);
  }
  FenwickTree<Trace> trace(entries);
  FenwickTree<double> floating(a);
  for (auto [p, i] : expected) a[p] += a[i];
  trace.add(4095, Trace(-1));
  floating.add(4095, -1.25);
  for (int i = 4095; i < count; i |= i + 1) {
    expected.emplace_back(i, -1);
    a[i] -= 1.25;
  }
  assert(Trace::calls == expected);
  for (int r = 0; r <= count; ++r) {
    double sum = 0;
    for (int i = r; i; i &= i - 1) sum += a[i - 1];
    assert(std::bit_cast<std::uint64_t>(floating.pref(r)) == std::bit_cast<std::uint64_t>(sum));
  }
  for (int n : {0, 1, 1023, 1024, 1025, 2047, 2048, 2049, 3071, 3072, 3073,
                4095, 4096, 4097, 8191, 8192, 8193, 12287, 12288, 12289, 1048577}) {
    std::vector<long long> values(n), prefix(n + 1);
    for (int i = 0; i < n; ++i) values[i] = i % 11 + 1;
    FenwickTree<long long> built(values), added(n);
    for (int i = 0; i < n; ++i) {
      if ((i + 1) % 1024 < 3) {
        built.add(i, -values[i]);
        values[i] = 0;
      }
      added.add(i, values[i]);
    }
    std::partial_sum(values.begin(), values.end(), prefix.begin() + 1);
    for (const auto* tree : {&built, &added}) {
      assert(tree->size() == n);
      for (int r = 0; r <= n; ++r) {
        if (n > 8192 && (r + 2) % 1024 > 4 && r != n) continue;
        int l = std::max(0, r - 1025);
        if (r) assert(tree->get(r - 1) == values[r - 1]);
        assert(tree->prefix_sum(r) == prefix[r]);
        assert(tree->sum(l, r) == prefix[r] - prefix[l]);
        for (long long x : {prefix[r] - 1, prefix[r], prefix[r] + 1}) {
          auto it = std::lower_bound(prefix.begin(), prefix.end(), x);
          assert(tree->lower_bound(x) == (it == prefix.end() ? n : it - prefix.begin()));
        }
      }
    }
    if (n) {
      built.add(n - 1, -100);
      assert(built.get(n - 1) == values.back() - 100 && built.pref(n) == prefix[n] - 100);
    }
  }
}
