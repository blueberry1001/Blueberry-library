#include <algorithm>
#include <array>
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>
#include "blueberry/graph/clique-enumeration.hpp"
#include "blueberry/graph/hopcroft-karp.hpp"
#include "blueberry/graph/low-link.hpp"
#include "blueberry/graph/triangle-enumeration.hpp"

using namespace std;
using Edges = vector<pair<int, int>>;

void check(bool ok) {
  if (!ok) throw runtime_error("graph regression");
}

void matches(int l, int r, const Edges& edges) {
  blueberry::HopcroftKarp g(l, r, edges);
  auto [a, b] = g.min_vertex_cover();
  vector<bool> left(l), right(r);
  for (int u : a) left[u] = true;
  for (int v : b) right[v] = true;
  for (auto [u, v] : edges) check(left[u] || right[v]);
  auto pairs = g.pairs();
  check(a.size() + b.size() == pairs.size() && int(pairs.size()) == g.size());
  for (auto [u, v] : pairs) check(g.left_match(u) == v && g.right_match(v) == u);
#ifdef GRAPH_COMPARE
  before::HopcroftKarp old(l, r, edges);
  check(old.pairs() == pairs && old.min_vertex_cover() == g.min_vertex_cover());
  for (int u = 0; u < l; ++u) check(g.left_match(u) == old.left_match(u));
  for (int v = 0; v < r; ++v) check(g.right_match(v) == old.right_match(v));
#endif
}

void undirected(int n, const Edges& edges, bool simple) {
  blueberry::LowLink g(n, edges);
  auto groups = g.groups();
  int total = 0;
  for (int i = 0; i < int(groups.size()); ++i) {
    check(!groups[i].empty());
    for (int v : groups[i]) { ++total; check(g.component(v) == i); }
  }
  check(total == n);
  for (int i = 0; i < int(edges.size()); ++i) {
    auto [u, v] = edges[i];
    check(g.is_bridge(i) == (g.component(u) != g.component(v)));
  }
#ifdef GRAPH_COMPARE
  before::LowLink old(n, edges);
  check(old.groups() == groups && old.bridges() == g.bridges() &&
        old.articulation_points() == g.articulation_points());
  for (int v = 0; v < n; ++v) check(old.is_articulation(v) == g.is_articulation(v));
#endif
  if (!simple) return;
  vector<vector<int>> cliques;
  vector<array<int, 3>> tri;
  blueberry::enumerate_cliques(n, edges, [&](const auto& c) { cliques.push_back(c); });
  blueberry::enumerate_triangles(n, edges, [&](int a, int b, int c) { tri.push_back({a, b, c}); });
  size_t triples = 0, sides = 0;
  for (const auto& c : cliques) { triples += c.size() == 3; sides += c.size() == 2; }
  check(triples == tri.size() && sides == edges.size());
#ifdef GRAPH_COMPARE
  size_t i = 0;
  before::enumerate_cliques(n, edges, [&](const auto& c) { check(c == cliques.at(i++)); });
  check(i == cliques.size());
  i = 0;
  before::enumerate_triangles(n, edges, [&](int a, int b, int c) { check(tri.at(i++) == array{a, b, c}); });
  check(i == tri.size());
#endif
}

int main() {
  mt19937 gen(20261212);
  matches(0, 2, {});
  matches(3, 2, {{0, 0}, {1, 1}});
  for (int mask = 0; mask < 65536; ++mask) {
    Edges e;
    for (int k = 0; k < 16; ++k) if (mask >> k & 1) e.emplace_back(k / 4, k % 4);
    shuffle(e.begin(), e.end(), gen);
    matches(4, 4, e);
  }
  for (int n = 0; n <= 6; ++n) for (int mask = 0; mask < (1 << (n * (n - 1) / 2)); ++mask) {
    Edges e;
    int k = 0;
    for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j)
      if (mask >> k++ & 1) e.emplace_back(i, j);
    shuffle(e.begin(), e.end(), gen);
    undirected(n, e, true);
  }
  for (int d : {1, 2, 63, 64, 65, 127, 128, 129}) {
    Edges e;
    for (int i = 1; i <= d; ++i) {
      e.emplace_back(0, i);
      for (int j = d + 1; j <= 2 * d; ++j) e.emplace_back(i, j);
      for (int j = max(1, i - 2); j < i; ++j) e.emplace_back(i, j);
    }
    shuffle(e.begin(), e.end(), gen);
    undirected(2 * d + 1, e, true);
  }
  for (int t = 0; t < 4000; ++t) {
    int n = 1 + gen() % 80, m = gen() % (6 * n);
    Edges e;
    for (int i = 0; i < m; ++i) {
      int u = gen() % n;
      e.emplace_back(u, gen() % n);
    }
    matches(n, n, e);
    undirected(n, e, false);
  }
  Edges path;
  for (int i = 1; i < 200000; ++i) {
    path.emplace_back(i - 1, i - 1);
    path.emplace_back(i - 1, i);
  }
  undirected(200000, path, false);
  path.emplace_back(199999, 0);
  matches(200000, 200000, path);
  cout << "graph checks passed\n";
}
