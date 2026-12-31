#include "blueberry/data-structure/persistent-segment-tree.hpp"
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <utility>
#include <vector>

using namespace std;

struct Affine {
  const int a, b;
  Affine(int x, int y) : a(x), b(y) {}
  bool operator==(const Affine&) const = default;
};

struct Compose {
  const int mod;
  explicit Compose(int m) : mod(m) {}
  Affine operator()(Affine&& f, Affine&& g) const { return (*this)(f, g); }
  Affine operator()(const Affine&, Affine&&) const = delete;
  Affine operator()(Affine&&, const Affine&) const = delete;
  Affine operator()(const Affine& f, const Affine& g) const {
    return {g.a * f.a % mod, (g.a * f.b + g.b) % mod};
  }
};

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 20261212ULL;
  mt19937_64 rng(seed);
  using Tree = blueberry::PersistentSegmentTree<Affine, Compose>;
  using Model = map<int, pair<int, int>>;
  for (int n : {0, 1, 2, 3, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, INT_MAX}) {
    for (bool dense : {false, true}) {
      if (dense && n == INT_MAX) continue;
      const int m = dense ? 10007 : 997;
      auto element = [&]() { return Affine(1 + rng() % (m - 1), rng() % m); };
      vector<Affine> initial;
      vector<Model> history(1);
      if (dense) for (int i = 0; i < n; ++i) {
        auto f = element();
        initial.push_back(f);
        history[0].emplace(i, pair{f.a, f.b});
      }
      Tree tree = dense ? Tree(initial, Compose(m), {1, 0}) : Tree(n, Compose(m), {1, 0});
      initial.clear();
      auto interval = [&](int v, int l, int r) {
        const auto& a = history[v];
        int zero = 0, one = 1;
        for (auto it = a.lower_bound(l); it != a.end() && it->first < r; ++it) {
          const auto [x, y] = it->second;
          zero = (x * zero + y) % m;
          one = (x * one + y) % m;
        }
        const Affine expected((one - zero + m) % m, zero);
        auto check = [&](const char* op, Affine got) {
          if (got == expected) return;
          cerr << "seed=" << seed << " n=" << n << " dense=" << dense << " version=" << v
               << " l=" << l << " r=" << r << " op=" << op << " expected=" << expected.a << ',' << expected.b
               << " actual=" << got.a << ',' << got.b << '\n';
          abort();
        };
        check("prod", tree.prod(v, l, r));
        if (r - l == 1) check("get", tree.get(v, l));
        if (l == 0 && r == n) check("all_prod", tree.all_prod(v));
      };
      if (tree.size() != n || tree.versions() != 1) abort();
      interval(0, 0, n);
      if (!n) continue;
      const int points[] = {0, n - 1, n / 2, n / 2 - (n > 1), (n - 1) / 3};
      for (int step = 0; step < 120; ++step) {
        int v = step < 16 || step % 4 == 1 ? step : step % 4 == 0 ? 0 : int(rng() % history.size());
        int p = step % 8 < 5 ? points[step % 8] : int(rng() % n);
        auto f = step % 13 == 12 ? Affine(1, 0) : element();
        auto next = history[v];
        auto& [x, y] = next.try_emplace(p, 1, 0).first->second;
        bool combine = (rng() & 1) != 0;
        if (combine) { x = x * f.a % m; y = (y * f.a + f.b) % m; }
        else { x = f.a; y = f.b; }
        int id = combine ? tree.apply(v, p, f) : tree.set(v, p, f);
        if (id != step + 1 || tree.versions() != id + 1) abort();
        history.push_back(std::move(next));
        interval(id, p, p + 1);
        interval(v, p, p + 1);
        interval(id, 0, p);
        interval(id, p, n);
      }
      for (int v = 0; v < tree.versions(); ++v) {
        interval(v, 0, n);
        for (int p : points) interval(v, p, p + 1);
        for (int p : {0, n / 2, n}) interval(v, p, p);
        if (n <= 9) for (int l = 0; l <= n; ++l) for (int r = l; r <= n; ++r) interval(v, l, r);
        for (int j = 0; j < 6; ++j) {
          int l = rng() % (n + 1ULL), r = rng() % (n + 1ULL);
          if (l > r) swap(l, r);
          interval(v, l, r);
        }
      }
    }
  }
}
