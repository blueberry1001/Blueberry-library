#include <algorithm>
#include <array>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include <atcoder/fenwicktree>
#include <atcoder/modint>
#include "blueberry/graph/euler-tour-tree.hpp"
#include "blueberry/graph/heavy-light-decomposition.hpp"
#include "blueberry/graph/linear-lca.hpp"
#include "blueberry/graph/rerooting.hpp"
#include "blueberry/graph/static-top-tree.hpp"

using namespace std;
using Mint = atcoder::modint998244353;
struct State { Mint sum, count; };
struct Vertex { Mint value, a = 1, b = 0; int count = 1; };
struct Path { Mint a, b; };
Path vertex(Vertex v, Mint light) { return {v.a, v.a * (v.value + light) + v.b * v.count}; }
Mint edge(Path p) { return p.b; }
Path compress(Path x, Path y) { return {x.a * y.a, x.a * y.b + x.b}; }
Mint rake(Mint x, Mint y) { return x + y; }
Mint identity_point() { return 0; }
using Top = blueberry::StaticTopTree<Vertex, Path, Mint, vertex, edge, compress, rake, identity_point>;

using S = long long;
S add(S x, S y) { return x + y; }
S zero() { return 0; }
S mapping(S f, S x, int n) { return x + f * n; }
using ETT = blueberry::EulerTourTree<S, add, zero, S, mapping, add, zero>;

int main(int argc, char** argv) {
  if (argc < 5 || argc > 7) return 2;
  const string target = argv[1], shape = argv[2];
  const int n = stoi(argv[3]), repeats = stoi(argv[4]);
  if (n <= 0 || n > numeric_limits<int>::max() / 4 || repeats <= 0) return 2;
  if (shape != "path" && shape != "star" && shape != "balanced" &&
      shape != "random" && shape != "shuffled") return 2;
  const int qcount = argc == 7 ? stoi(argv[6]) : n;
  if (qcount <= 0 || (qcount != n && target != "linear" && target != "hld")) return 2;
  const bool dynamic = target == "mixed" || target == "vertex" || target == "update";
  mt19937 rng(argc >= 6 ? stoul(argv[5]) : 20261212);
  vector<int> label(n), parent(n, -1);
  iota(label.begin(), label.end(), 0);
  if (shape == "shuffled") shuffle(label.begin() + 1, label.end(), rng);
  vector<pair<int, int>> edges(n - 1);
  for (int v = 1; v < n; ++v) {
    int u = shape == "path" ? v - 1 : shape == "star" ? 0 :
            shape == "balanced" ? (v - 1) / 2 : int(rng() % v);
    parent[v] = u;
    edges[v - 1] = {label[u], label[v]};
  }
  vector<Mint> a(n), b(n), c(n);
  for (int v = 0; v < n; ++v) {
    a[v] = rng(); b[v] = rng(); c[v] = rng();
  }
  vector<Vertex> initial;
  if (target == "static") {
    initial.resize(n);
    initial[0].value = a[0];
    for (int i = n - 2; i >= 0; --i) {
      auto [u, v] = edges[i];
      auto& x = initial[v];
      x.value = a[v]; x.a = b[i]; x.b = c[i];
      initial[u].count += x.count;
    }
  }
  if (shape == "shuffled") {
    shuffle(edges.begin(), edges.end(), rng);
    for (auto& [u, v] : edges) if (rng() & 1) swap(u, v);
  }
  vector<vector<int>> tree;
  using Query = std::array<int, 4>;
  vector<Query> queries;
  vector<long long> answers;
  vector<S> weights;
  if (dynamic) {
    weights.resize(n);
    for (auto& x : weights) x = rng() % 101;
    queries.resize(n);
    answers.resize(n);
    const int cycle = target == "update" ? 2 : 3;
    for (int i = 0; i < n; ++i) {
      int type = i % cycle;
      if (type == 2) {
        int child = 2 + int(rng() % (n - 2)), old = parent[child];
        int next = rng() % (child - 1);
        if (next >= old) ++next;
        queries[i] = {2, label[child], label[old], label[next]};
        parent[child] = next;
      } else if (type == 1 && target == "vertex") {
        queries[i] = {3, int(rng() % n), -1, 1 + int(rng() % 9)};
      } else {
        int child = n == 1 ? 0 : 1 + int(rng() % (n - 1));
        int u = label[child], v = child ? label[parent[child]] : -1;
        if (child && (rng() & 1)) swap(u, v);
        queries[i] = {type, u, v, 1 + int(rng() % 9)};
      }
    }
  } else if (target != "rerooting") {
    tree.resize(n);
    for (auto [u, v] : edges) {
      tree[u].push_back(v);
      tree[v].push_back(u);
    }
    queries.resize(qcount);
    answers.resize(qcount);
    for (auto& q : queries)
      q = {int(rng() % n), int(rng() % n), int(rng() % Mint::mod()), int(rng() % Mint::mod())};
  }
  clock_t build{}, ops{};
  uint64_t checksum = 0;
  auto record = [&](uint64_t value) { checksum = checksum * 1000000007 + value; };
  for (int rep = 0; rep < repeats; ++rep) {
    if (target == "rerooting") {
      auto start = std::clock();
      auto result = blueberry::rerooting(n, edges, State{0, 0},
          [](State x, State y) { return State{x.sum + y.sum, x.count + y.count}; },
          [&](State x, int v) { return State{x.sum + a[v], x.count + 1}; },
          [&](State x, int id, int, int) { return State{b[id] * x.sum + c[id] * x.count, x.count}; });
      build += std::clock() - start;
      for (auto x : result) record(x.sum.val());
      continue;
    } else if (target == "static") {
      auto values = initial;
      auto start = std::clock();
      Top top(tree, values);
      auto built = std::clock();
      for (int i = 0; i < n; ++i) {
        auto [u, v, x, y] = queries[i];
        if (i % 2 && u != 0) { values[u].a = x; values[u].b = y; }
        else values[u].value = x;
        top.set(u, values[u]);
        answers[i] = top.all_prod().b.val();
      }
      ops += std::clock() - built;
      build += built - start;
    } else if (target == "linear") {
      auto start = std::clock();
      blueberry::LinearLCA lca(tree);
      auto built = std::clock();
      for (int i = 0; i < qcount; ++i) answers[i] = lca.lca(queries[i][0], queries[i][1]);
      ops += std::clock() - built;
      build += built - start;
    } else if (target == "hld") {
      auto start = std::clock();
      blueberry::HLD hld(tree);
      build += std::clock() - start;
      atcoder::fenwick_tree<long long> fenwick(n);
      for (int v = 0; v < n; ++v) fenwick.add(hld.in(v), a[v].val());
      start = std::clock();
      for (int i = 0; i < qcount; ++i) {
        auto [u, v, x, y] = queries[i];
        if (i % 2) fenwick.add(hld.in(u), x);
        else {
          long long sum = 0;
          hld.vertex_query(u, v, [&](int l, int r) { sum += fenwick.sum(l, r); });
          answers[i] = sum;
        }
      }
      ops += std::clock() - start;
    } else if (dynamic) {
      auto start = std::clock();
      ETT t(weights);
      for (auto [u, v] : edges) if (!t.link(u, v)) return 3;
      auto built = std::clock();
      for (int i = 0; i < n; ++i) {
        auto [type, u, v, x] = queries[i];
        if (type == 0) answers[i] = t.prod(u, v);
        else if (type == 1) t.apply(u, v, x);
        else if (type == 2) {
          if (!t.cut(u, v) || !t.link(u, x)) return 3;
        } else t.set(u, t.get(u) + x);
      }
      ops += std::clock() - built;
      build += built - start;
      record(t.prod(0));
    } else return 2;
    for (auto x : answers) record(x);
  }
  cout << build << ' ' << ops << ' ' << CLOCKS_PER_SEC << ' ' << checksum << '\n';
}
