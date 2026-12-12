#include "blueberry/data-structure/offline-fenwick-tree-2d.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <random>
#include <utility>
#include <vector>

struct Coord {
  int x;
  explicit Coord(int v) : x(v) {}
  bool operator<(const Coord& b) const { return x < b.x; }
  bool operator==(const Coord&) const = default;
};
struct Weight {
  int x;
  explicit Weight(int v = 0) : x(v) {}
  Weight(const Weight&) = default;
  Weight& operator=(const Weight&) = delete;
  void operator+=(const Weight& b) { x += b.x; }
  Weight operator+(const Weight& b) const { return Weight(x + b.x); }
  Weight operator-(const Weight& b) const { return Weight(x - b.x); }
};
void check(bool ok) { if (!ok) std::abort(); }

int main(int argc, char** argv) {
  std::mt19937_64 rng(argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20261212);
  for (int n : {0, 1, 2, 3, 7, 8, 9, 31, 32, 33, 63, 64, 65, 127, 255, 256, 257}) {
    for (int mode = 0; mode < 3; ++mode) {
      std::vector<std::pair<Coord, Coord>> points;
      for (int i = 0; i < n; ++i)
        for (int j : {0, 0, 0, i % 5, 2 * i - n, n - 2 * i})
          points.emplace_back(mode == 1 ? 0 : 2 * i - n, mode == 2 ? 0 : j);
      std::shuffle(points.begin(), points.end(), rng);
      blueberry::OfflineFenwickTree2D<Weight, Coord> tree(points);
      std::map<std::pair<int, int>, int> weights;
      for (auto [x, y] : points) {
        int w = int(rng() % 31) - 15;
        tree.add(x, y, Weight{w});
        weights[{x.x, y.x}] += w;
      }
      check(tree.size() == int(weights.size()));
      auto bound = [&] { return int(rng() % (2 * n + 9)) - n - 4; };
      for (int i = 0; i < 200; ++i) {
        int l = bound(), r = bound(), d = bound(), u = bound();
        if (l > r) std::swap(l, r);
        if (d > u) std::swap(d, u);
        int pref = 0, sum = 0;
        for (const auto& [p, w] : weights) if (p.first < r && p.second < u) {
          pref += w;
          if (l <= p.first && d <= p.second) sum += w;
        }
        check(tree.pref(Coord(r), Coord(u)).x == pref);
        check(tree.sum(Coord(l), Coord(d), Coord(r), Coord(u)).x == sum);
      }
    }
  }
  constexpr int n = 19, m = 11;
  std::vector<std::pair<int, int>> grid;
  for (int i = 0; i < n; ++i) for (int j = 0; j < m; ++j) grid.emplace_back(i * 2, j * 2);
  blueberry::OfflineFenwickTree2D<double, int> tree(grid);
  double a[n + 1][m + 1]{};
  constexpr double values[] = {1e22, 1, -1e22, -3, 1e-15, 0.25};
  auto pref = [&](int x, int y) {
    double ans = 0;
    for (int i = (x + 1) / 2; i; i &= i - 1)
      for (int j = (y + 1) / 2; j; j &= j - 1) ans += a[i][j];
    return ans;
  };
  auto bits = [](double x) { return std::bit_cast<std::uint64_t>(x); };
  for (int t = 0; t < 4096; ++t) {
    auto [x, y] = grid[rng() % grid.size()];
    double w = values[rng() % 6];
    tree.add(x, y, w);
    for (int i = x / 2 + 1; i <= n; i += i & -i)
      for (int j = y / 2 + 1; j <= m; j += j & -j) a[i][j] += w;
    int l = rng() % (2 * n + 1), r = rng() % (2 * n + 1);
    int d = rng() % (2 * m + 1), u = rng() % (2 * m + 1);
    if (l > r) std::swap(l, r);
    if (d > u) std::swap(d, u);
    double expected = l == r || d == u ? 0 : pref(r, u) - pref(l, u) - pref(r, d) + pref(l, d);
    check(bits(tree.pref(r, u)) == bits(pref(r, u)));
    check(bits(tree.sum(l, d, r, u)) == bits(expected));
  }
}
