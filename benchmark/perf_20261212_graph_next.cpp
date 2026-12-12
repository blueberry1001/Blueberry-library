#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "blueberry/graph/clique-enumeration.hpp"
#include "blueberry/graph/hopcroft-karp.hpp"
#include "blueberry/graph/low-link.hpp"
#include "blueberry/graph/triangle-enumeration.hpp"

using namespace std;
using Edges = vector<pair<int, int>>;

template<class Run>
void measure(const string& name, int n, const Edges& edges, int batch, Run run) {
  const uint64_t expected = run();
  uint64_t sum = 0;
  auto start = chrono::steady_clock::now();
  auto cpu = clock();
  for (int i = 0; i < batch; ++i) sum += run();
  auto ticks = clock() - cpu;
  auto wall = chrono::duration_cast<chrono::nanoseconds>(chrono::steady_clock::now() - start).count();
  if (sum != batch * expected) throw runtime_error("unstable checksum");
  cout << name << ',' << n << ',' << edges.size() << ',' << batch << ',' << expected << ','
       << ticks * 1000000000LL / CLOCKS_PER_SEC << ',' << wall << '\n';
}

int main() {
  mt19937 gen(20261212);
  constexpr int large = 60000;
  for (string shape : {"tiny", "empty", "identity", "hub", "chain", "sparse", "unbalanced", "stairs"}) {
    int n = shape == "tiny" ? 8 : large;
    int r = shape == "unbalanced" ? n / 4 : n;
    Edges e;
    if (shape == "identity") for (int i = 0; i < n; ++i) e.emplace_back(i, i);
    if (shape == "hub") for (int i = 0; i < n; ++i) e.emplace_back(i, 0);
    if (shape == "chain" || shape == "stairs") {
      int u = 0;
      for (int k = 2; u < n; ++k) {
        int end = shape == "chain" ? n : min(n, u + k);
        for (int i = u; i + 1 < end; ++i) {
          e.emplace_back(i, i);
          e.emplace_back(i, i + 1);
        }
        e.emplace_back(end - 1, u);
        u = end;
      }
    }
    if (shape == "tiny" || shape == "sparse" || shape == "unbalanced") {
      for (int i = 0; i < 4 * n; ++i) {
        int u = gen() % n;
        e.emplace_back(u, gen() % r);
      }
    }
    measure("match-" + shape, n, e, n < 10 ? 3000 : 1, [&] {
      blueberry::HopcroftKarp g(n, r, e);
      return 1000003ULL * g.size() + g.left_match(0) + g.right_match(r - 1);
    });
    if (shape == "identity" || shape == "sparse" || shape == "unbalanced") {
      blueberry::HopcroftKarp g(n, r, e);
      measure("cover-" + shape, n, e, 8, [&] {
        auto [a, b] = g.min_vertex_cover();
        return 1000003ULL * a.size() + b.size();
      });
    }
  }
  for (string shape : {"tiny", "path", "star", "parallel", "loops", "ring", "shuffled", "random", "mixed", "one"}) {
    int n = shape == "tiny" ? 12 : large;
    Edges e;
    if (shape == "one") e.emplace_back(0, n - 1);
    if (shape == "path" || shape == "ring" || shape == "parallel" || shape == "star" || shape == "shuffled") {
      for (int i = 1; i < n; ++i) {
        e.emplace_back(shape == "star" ? 0 : i - 1, i);
        if (shape == "parallel") e.emplace_back(i, i - 1);
      }
      if (shape == "ring") e.emplace_back(n - 1, 0);
      if (shape == "shuffled") shuffle(e.begin(), e.end(), gen);
    }
    if (shape == "loops") for (int i = 0; i < n; ++i) e.emplace_back(i, i);
    if (shape == "tiny" || shape == "random" || shape == "mixed") {
      for (int i = 0; i < 3 * n; ++i) {
        int u = gen() % n;
        e.emplace_back(u, shape == "mixed" && i % 2 ? u : int(gen() % n));
      }
    }
    measure("low-" + shape, n, e, n < 20 ? 2000 : 2, [&] {
      blueberry::LowLink g(n, e);
      return (1000003ULL * g.bridges().size() + g.articulation_points().size()) * 31 + g.component(n - 1);
    });
  }
  for (string shape : {"tiny", "path", "star", "complete", "random", "bip64", "bip65", "bip129", "skew", "dense"}) {
    int n = large;
    Edges e;
    if (shape == "path" || shape == "star") {
      for (int i = 1; i < n; ++i) e.emplace_back(shape == "star" ? 0 : i - 1, i);
    } else if (shape == "skew") {
      constexpr int d = 32, a = d * d * d / 2;
      n = 2 * d + 3 * a;
      for (int i = 0; i < d; ++i) for (int j = d; j < 2 * d; ++j) e.emplace_back(i, j);
      for (int i = 0; i < a; ++i) {
        e.emplace_back(2 * d + i, i % d);
        e.emplace_back(2 * d + i, (i + 1) % d);
      }
      for (int i = 0; i < 2 * a; ++i) e.emplace_back(2 * d + a + i, d + i % d);
    } else {
      bool bip = shape.starts_with("bip");
      n = bip ? 2 * stoi(shape.substr(3)) : shape == "tiny" ? 6 : shape == "complete" ? 17 :
          shape == "dense" ? 520 : 100;
      for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) {
        if (bip ? i < n / 2 && j >= n / 2 : shape != "random" || gen() % 4 == 0) e.emplace_back(i, j);
      }
      shuffle(e.begin(), e.end(), gen);
    }
    if (shape != "dense") measure("clique-" + shape, n, e, n < 10 ? 2000 : n == 100 ? 8 : 1, [&] {
      uint64_t sum = 1;
      blueberry::enumerate_cliques(n, e, [&](const auto& c) { sum = sum * 31 + c.size() * 65537 + c.back(); });
      return sum;
    });
    measure("triangle-" + shape, n, e, n <= 17 ? 2000 : n == 100 ? 128 : n < 300 ? 8 : 1, [&] {
      uint64_t sum = 1;
      blueberry::enumerate_triangles(n, e, [&](int a, int b, int c) { sum = sum * 31 + a + 37 * b + 71 * c; });
      return sum;
    });
  }
}
