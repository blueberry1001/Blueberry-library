#include "blueberry/data-structure/weighted-wavelet-matrix.hpp"
#include <array>
#include <cassert>
#include <vector>

struct Key {
  int x;
  explicit Key(int rank) : x(31 * rank - 111) {}
  Key(const Key&) = default;
  Key(Key&&) = delete;
  Key& operator=(const Key&) = default;
  bool operator<(const Key& other) const { return x < other.x; }
  bool operator==(const Key& other) const { return x == other.x; }
};

template<bool Locked>
struct Weight {
  int x = 0;
  explicit Weight(int v = 0) : x(v) {}
  Weight(const Weight& other) : x(other.x) {}
  Weight(Weight&&) requires (Locked) = delete;
  Weight& operator=(Weight&) = default;
  Weight& operator=(Weight&&) = delete;
  void operator+=(const Weight& other) { x += other.x; }
  Weight operator-(const Weight& other) const { return Weight(x - other.x); }
};

int main() {
  using W = Weight<false>;
  for (int n : {63, 64, 65, 4095, 4096, 4097}) for (int k : {2, 8, 9, 17}) {
    for (int hot : {0, 1, k - 1}) {
      std::vector<int> rank(n, hot);
      for (int i = 0; i < k; ++i) rank[i * (n - 1) / (k - 1)] = i;
      std::vector<Key> keys;
      std::vector<W> weights(n);
      for (int i = 0; i < n; ++i) {
        keys.emplace_back(rank[i]);
        weights[i].x = (37 * i) % 101 - 49;
      }
      blueberry::WeightedWaveletMatrix<Key, Weight<true>> locked(keys, std::vector<Weight<true>>(n));
      locked.add(n - 1, Weight<true>(5));
      assert(locked.size() == n);
      blueberry::WeightedWaveletMatrix<Key, W> tree(keys, weights);
      tree.add(n / 2, W(-111));
      weights[n / 2].x -= 111;
      auto copy = tree;
      auto changed = weights;
      for (int i : {0, 62, 63, 64, n - 1}) if (i < n) {
        copy.add(i, W(i + 7));
        changed[i].x += i + 7;
      }
      auto check = [&](const auto& wm, const auto& a) {
        for (int r : {0, 63, 64, 65, n - 1, n}) if (r <= n) {
          for (int l : {0, 63, 64}) if (l <= r) {
            std::array<int, 18> sums{};
            for (int i = l; i < r; ++i) sums[rank[i] + 1] += a[i].x;
            for (int i = 1; i <= k; ++i) sums[i] += sums[i - 1];
            assert(wm.sum(l, r).x == sums[k]);
            for (int hi = 0; hi <= k; ++hi) {
              assert(wm.sum(l, r, Key(hi)).x == sums[hi]);
              for (int lo = 0; lo <= hi; ++lo)
                assert(wm.sum(l, r, Key(lo), Key(hi)).x == sums[hi] - sums[lo]);
            }
          }
        }
      };
      check(tree, weights);
      check(copy, changed);
    }
  }
}
