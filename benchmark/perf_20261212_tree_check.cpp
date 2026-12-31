#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include "blueberry/graph/euler-tour-tree.hpp"
#include "blueberry/graph/heavy-light-decomposition.hpp"
#include "blueberry/graph/linear-lca.hpp"
#include "blueberry/graph/rerooting.hpp"

void require(bool ok) { if (!ok) std::abort(); }

struct State {
  std::string s;
  explicit State(std::string text) : s(std::move(text)) {}
};

void check_rerooting() {
  using Edges = std::vector<std::pair<int, int>>;
  int calls = 0;
  auto solve = [&](int n, const Edges& edges) {
    return blueberry::rerooting(n, edges, State{""},
        [&](const State& a, const State& b) { ++calls; return State{a.s + b.s}; },
        [&](const State& x, int v) { ++calls; return State{char('0' + v) + x.s}; },
        [&](const State& x, int id, int from, int to) {
          ++calls;
          return State{std::string{char('a' + id), char('A' + from), char('A' + to)} + x.s};
        });
  };
  require(solve(0, {}).empty() && calls == 0);
  require(solve(1, {})[0].s == "0");
  const Edges edges{{2, 1}, {0, 1}, {1, 3}};
  const auto dp = solve(4, edges);
  require(dp.size() == 4 && dp[0].s == "0bBA1aCB2cDB3" && dp[1].s == "1aCB2bAB0cDB3");
  require(dp[2].s == "2aBC1bAB0cDB3" && dp[3].s == "3cBD1aCB2bAB0");
  auto ok = blueberry::rerooting(4, edges, true, [](bool a, bool b) { return a && b; },
      [](bool x, int) { return x; },
      [](bool x, int id, int from, int) { return x && (id != 0 || from == 1); });
  require(ok == std::vector<bool>({false, false, true, false}));
}

struct Affine { int a, b; };
int sum(int x, int y) { return x + y; }
int zero() { return 0; }
int apply(Affine f, int x, int n) { return f.a * x + f.b * n; }
Affine compose(Affine f, Affine g) { return {f.a * g.a, f.a * g.b + f.b}; }
Affine id() { return {1, 0}; }

void check_tour() {
  blueberry::EulerTourTree<int, sum, zero, Affine, apply, compose, id> t({1, 2, 3, 4, 5});
  require(t.link(1, 0) && t.link(1, 2) && t.link(3, 1) && t.link(4, 3));
  t.apply(1, 0, {2, 1});
  t.apply(1, 2, {-1, 2});
  t.apply(3, 1, {3, -1});
  auto copy = t;
  require(t.cut(1, 3) && t.link(4, 0));
  require(t.prod(0, 4) == 5 && t.prod(4, 0) == -50);
  require(t.prod(3, 4) == -22 && t.prod(4, 3) == -23);
  require(copy.prod(1, 0) == -46 && copy.prod(0, 1) == 1);
}

void check_chain(std::mt19937& rng) {
  for (int n : {1, 2, 15, 16, 17, 255, 256, 257}) {
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), rng);
    std::vector<std::vector<int>> tree(n);
    for (int i = 1; i < n; ++i) {
      tree[order[i - 1]].push_back(order[i]);
      tree[order[i]].push_back(order[i - 1]);
    }
    blueberry::LinearLCA lca(tree, order[0]);
    blueberry::HLD hld(tree, order[0]);
    for (int i = 0; i < n; ++i) {
      const int u = order[i];
      require(hld.in(u) == i && hld.out(u) == n && hld.vertex_at(i) == u);
      for (int j = 0; j < n; ++j) {
        const int v = order[j], length = std::abs(i - j);
        require(lca.lca(u, v) == order[std::min(i, j)] && lca.distance(u, v) == length);
        require(hld.jump(u, v, length) == v);
        require(hld.jump(u, v, length / 2) == order[i + (j - i) / 2]);
        for (bool edge : {false, true}) {
          int calls = 0;
          hld.path_query(u, v, [&](int l, int r, bool reversed) {
            ++calls;
            require(l == std::min(i, j) + int(edge) && r == std::max(i, j) + 1);
            require(reversed == (i > j));
          }, edge);
          require(calls == int(!edge || i != j));
        }
      }
    }
  }
}

int main(int argc, char** argv) {
  check_rerooting();
  check_tour();
  blueberry::HLD tied({{}, {0, 4}, {5, 1, 3}, {7, 8}, {}, {6, 9}, {}, {}, {}, {}}, 2);
  const int order[]{2, 5, 6, 9, 3, 7, 8, 1, 0, 4};
  for (int i = 0; i < 10; ++i) require(tied.vertex_at(i) == order[i]);
  std::mt19937 rng(argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 20261212);
  for (int n : {1, 2, 7, 16, 33, 65, 127, 255, 256, 257}) {
    std::vector<int> label(n), parent(n), depth(n);
    std::iota(label.begin(), label.end(), 0);
    std::shuffle(label.begin(), label.end(), rng);
    std::vector<std::vector<int>> tree(n);
    for (int i = 1; i < n; ++i) {
      const int v = label[i], p = label[rng() % i];
      parent[v] = p;
      depth[v] = depth[p] + 1;
      tree[v].push_back(p);
      tree[p].push_back(v);
    }
    for (auto& neighbors : tree) std::shuffle(neighbors.begin(), neighbors.end(), rng);
    blueberry::LinearLCA lca(tree, label[0]);
    blueberry::HLD hld(tree, label[0]);
    for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v) {
      int a = u, b = v;
      while (depth[a] > depth[b]) a = parent[a];
      while (depth[b] > depth[a]) b = parent[b];
      while (a != b) a = parent[a], b = parent[b];
      require(lca.lca(u, v) == a && hld.lca(u, v) == a);
      require(hld.jump(u, v, depth[u] - depth[a]) == a);
    }
  }
  check_chain(rng);
}
