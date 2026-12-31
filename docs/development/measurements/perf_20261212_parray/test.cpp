#include "blueberry/data-structure/persistent-array.hpp"
#include "blueberry/data-structure/persistent-union-find.hpp"
#include <algorithm>
#include <array>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <type_traits>
#include <vector>
using namespace std;

struct Big {
  array<int, 64> data{};
  Big() = default;
  explicit Big(int x) { iota(data.begin(), data.end(), x); }
  Big(const Big&) = default;
  Big& operator=(const Big&) = default;
  Big(Big&&) = delete;
  Big& operator=(Big&&) = delete;
  bool operator==(const Big&) const = default;
};

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 1;
  mt19937_64 rng(seed);
  auto check = [&](bool ok, const char* op, int n, int v, int p) {
    if (ok) return;
    cerr << "seed=" << seed << " op=" << op << " n=" << n << " version=" << v << " p=" << p << '\n';
    exit(1);
  };
  vector<int> sizes{INT_MAX};
  for (int k = 0; k <= 15; ++k)
    for (int d : {-1, 0, 1}) sizes.push_back((1 << (2 * k)) + d);
  for (int n : sizes) {
    auto exercise = [&]<class T>(auto& a, const vector<int>& pos, const vector<T>& init) {
      int m = static_cast<int>(pos.size());
      vector<vector<T>> hist(1, init);
      check(a.size() == n && a.versions() == 1, "init", n, 0, -1);
      for (int t = 1; t <= 24; ++t) {
        int v = t <= 4 ? t - 1 : rng() % t;
        hist.push_back(hist[v]);
        if (!m || t % 3 == 0) {
          check(a.fork(v) == t, "fork", n, v, -1);
        } else {
          int i = t == 1 ? 0 : t == 2 ? m - 1 : rng() % m;
          const T value(static_cast<int>(rng() % (is_same_v<T, bool> ? 2 : 100000)));
          hist[t][i] = value;
          check(a.set(v, pos[i], value) == t, "set", n, v, pos[i]);
        }
      }
      check(a.versions() == 25, "versions", n, 24, -1);
      for (int v = 0; v <= 24; ++v)
        for (int i = 0; i < m; ++i)
          check(a.get(v, pos[i]) == hist[v][i], "get", n, v, pos[i]);
    };
    auto dense = [&](auto sample) {
      using T = decltype(sample);
      vector<int> pos(n);
      iota(pos.begin(), pos.end(), 0);
      vector<T> init;
      for (int p : pos) init.emplace_back(is_same_v<T, bool> ? p % 2 : p);
      blueberry::PersistentArray<T> a(init);
      exercise(a, pos, init);
    };
    if (n <= 4097) { dense(0); dense(false); }
    if (n <= 65) dense(Big{});
    vector<int> pos;
    if (n) {
      pos = {0, min(1, n - 1), n / 2, max(0, n - 2), n - 1};
      for (int i = 0; i < 5; ++i) pos.push_back(rng() % n);
      sort(pos.begin(), pos.end());
      pos.erase(unique(pos.begin(), pos.end()), pos.end());
    }
    int m = static_cast<int>(pos.size());
    blueberry::PersistentArray<const int> filled(n, -7);
    exercise(filled, pos, vector<int>(m, -7));
    blueberry::PersistentUnionFind uf(n);
    vector<vector<int>> labels(1, pos);
    vector<int> components{n};
    for (int t = 1; m && t <= 48; ++t) {
      int v = t <= 2 ? 0 : t == 3 ? 1 : rng() % t;
      int i = t == 1 ? 0 : t <= 3 ? m - 1 : rng() % m;
      int j = t == 1 ? min(1, m - 1) : t <= 3 ? 0 : rng() % m;
      auto next = labels[v];
      int x = next[i], y = next[j];
      if (count(next.begin(), next.end(), x) < count(next.begin(), next.end(), y)) swap(x, y);
      replace(next.begin(), next.end(), y, x);
      labels.push_back(next);
      components.push_back(components[v] - (x != y));
      check(uf.merge(v, pos[i], pos[j]) == t, "merge", n, v, pos[i]);
    }
    check(uf.size() == n && uf.versions() == int(labels.size()), "UF versions", n, 0, -1);
    for (int v = 0; v < uf.versions(); ++v) {
      check(uf.components(v) == components[v], "components", n, v, -1);
      const auto& row = labels[v];
      for (int i = 0; i < m; ++i) {
        check(uf.leader(v, pos[i]) == row[i], "leader", n, v, pos[i]);
        int j = (i + 1) % m;
        check(uf.same(v, pos[i], pos[j]) == (row[i] == row[j]), "same", n, v, pos[i]);
        check(uf.comp_size(v, pos[i]) == count(row.begin(), row.end(), row[i]), "size", n, v, pos[i]);
      }
    }
  }
  cout << "ok seed=" << seed << '\n';
}
