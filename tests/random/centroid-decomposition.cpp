#include <algorithm>
#include <bit>
#include <cstdlib>
#include <iostream>
#include <map>
#include <queue>
#include <random>
#include <set>
#include <utility>
#include <vector>

#include "blueberry/graph/centroid-decomposition.hpp"

using Graph = std::vector<std::vector<int>>;

unsigned long long seed;

void require(bool ok, const Graph& g, const char* operation, long long expected,
             long long actual) {
  if (ok) return;
  std::cerr << "seed=" << seed << " n=" << g.size() << " edges=";
  for (int u = 0; u < static_cast<int>(g.size()); ++u)
    for (int v : g[u])
      if (u < v) std::cerr << '(' << u << ',' << v << ')';
  std::cerr << " operation=" << operation << " expected=" << expected
            << " actual=" << actual << '\n';
  std::exit(1);
}

std::vector<int> bfs(const Graph& g, int source, const std::vector<bool>& blocked) {
  const int n = static_cast<int>(g.size());
  std::vector<int> dist(n, -1);
  if (blocked[source]) return dist;
  std::queue<int> q;
  q.push(source);
  dist[source] = 0;
  while (!q.empty()) {
    int v = q.front();
    q.pop();
    for (int w : g[v])
      if (!blocked[w] && dist[w] < 0) {
        dist[w] = dist[v] + 1;
        q.push(w);
      }
  }
  return dist;
}

void check(const Graph& g) {
  const int n = static_cast<int>(g.size());
  const blueberry::CentroidDecomposition cd(g);
  require(cd.size() == n, g, "size", n, cd.size());
  if (!n) return;
  std::vector<std::vector<int>> dist(n), component(n);
  for (int c = 0; c < n; ++c) {
    dist[c] = bfs(g, c, std::vector<bool>(n, false));
    std::vector<bool> removed(n, false);
    removed[c] = true;
    component[c].assign(n, -1);
    int label = 0;
    for (int v = 0; v < n; ++v) {
      if (v == c || component[c][v] >= 0) continue;
      auto d = bfs(g, v, removed);
      for (int u = 0; u < n; ++u)
        if (d[u] >= 0) component[c][u] = label;
      ++label;
    }
  }
  std::vector<std::vector<int>> children(n);
  int roots = 0;
  for (int v = 0; v < n; ++v) {
    int p = cd.parent(v);
    require(p == -1 || (0 <= p && p < n && p != v), g, "parent-range", v, p);
    if (p < 0)
      ++roots;
    else
      children[p].push_back(v);
  }
  require(roots == 1, g, "root-count", 1, roots);
  std::vector<int> order;
  for (int v = 0; v < n; ++v)
    if (cd.parent(v) < 0) order.push_back(v);
  for (std::size_t i = 0; i < order.size(); ++i)
    for (int v : children[order[i]]) order.push_back(v);
  require(static_cast<int>(order.size()) == n, g, "parent-tree", n, order.size());
  std::vector<int> subtree(n, 1);
  for (auto it = order.rbegin(); it != order.rend(); ++it)
    for (int v : children[*it]) subtree[*it] += subtree[v];
  std::vector<std::map<int, blueberry::CentroidDecomposition::Entry>> entry(n);
  for (int v = 0; v < n; ++v) {
    const auto& ancestors = cd.ancestors(v);
    require(!ancestors.empty(), g, "ancestors-empty", 1, 0);
    require(static_cast<int>(ancestors.size()) <=
                static_cast<int>(std::bit_width(static_cast<unsigned>(n))),
            g, "ancestors-length", std::bit_width(static_cast<unsigned>(n)),
            ancestors.size());
    std::vector<int> chain;
    for (int v2 = v; v2 >= 0; v2 = cd.parent(v2)) chain.push_back(v2);
    std::reverse(chain.begin(), chain.end());
    require(chain.size() == ancestors.size(), g, "chain-length", chain.size(),
            ancestors.size());
    for (std::size_t i = 0; i < ancestors.size(); ++i) {
      const auto& e = ancestors[i];
      require(e.centroid == chain[i], g, "chain-order", chain[i], e.centroid);
      require(e.distance == dist[v][e.centroid], g, "distance",
              dist[v][e.centroid], e.distance);
      require(entry[v].emplace(e.centroid, e).second, g, "duplicate-ancestor", 1, 0);
      if (e.centroid == v)
        require(e.distance == 0 && e.branch == -1, g, "self-entry", -1, e.branch);
      else
        require(e.branch >= 0, g, "branch-range", 0, e.branch);
    }
    require(ancestors.back().centroid == v, g, "last-ancestor", v,
            ancestors.back().centroid);
    require(cd.parent(ancestors.front().centroid) == -1, g, "first-ancestor-root",
            -1, cd.parent(ancestors.front().centroid));
  }
  for (int c = 0; c < n; ++c) {
    std::vector<bool> blocked(n, false);
    for (const auto& e : cd.ancestors(c))
      if (e.centroid != c) blocked[e.centroid] = true;
    auto reach = bfs(g, c, blocked);
    int component_size = 0;
    for (int d : reach) component_size += d >= 0;
    require(subtree[c] == component_size, g, "subtree-component", component_size,
            subtree[c]);
    std::set<int> branches;
    std::map<int, int> branch_size;
    for (int v = 0; v < n; ++v) {
      auto it = entry[v].find(c);
      if (it == entry[v].end() || v == c) continue;
      branches.insert(it->second.branch);
      ++branch_size[it->second.branch];
    }
    require(static_cast<int>(branches.size()) ==
                static_cast<int>(children[c].size()),
            g, "branch-count", children[c].size(), branches.size());
    int expected_branch = 0;
    for (int b : branches) {
      require(b == expected_branch, g, "branch-contiguous", expected_branch, b);
      ++expected_branch;
    }
    std::vector<int> child_sizes, branch_sizes;
    for (int v : children[c]) {
      child_sizes.push_back(subtree[v]);
      require(subtree[v] * 2 <= subtree[c], g, "centroid-property", subtree[c] / 2,
              subtree[v]);
    }
    for (auto& [b, size] : branch_size) branch_sizes.push_back(size);
    std::sort(child_sizes.begin(), child_sizes.end());
    std::sort(branch_sizes.begin(), branch_sizes.end());
    require(child_sizes == branch_sizes, g, "branch-sizes", child_sizes.size(),
            branch_sizes.size());
    if (n <= 64)
      for (int u = 0; u < n; ++u)
        for (int v = 0; v < n; ++v) {
          auto iu = entry[u].find(c), iv = entry[v].find(c);
          if (iu == entry[u].end() || iv == entry[v].end() || u == c || v == c)
            continue;
          bool same_branch = iu->second.branch == iv->second.branch;
          bool same_component = component[c][u] == component[c][v];
          require(same_branch == same_component, g, "branch-component",
                  same_component, same_branch);
        }
  }
}

Graph relabel(Graph g, std::mt19937_64& rng) {
  const int n = static_cast<int>(g.size());
  std::vector<int> perm(n);
  for (int i = 0; i < n; ++i) perm[i] = i;
  std::shuffle(perm.begin(), perm.end(), rng);
  Graph h(n);
  for (int u = 0; u < n; ++u)
    for (int v : g[u]) h[perm[u]].push_back(perm[v]);
  for (auto& adj : h) std::shuffle(adj.begin(), adj.end(), rng);
  return h;
}

int main(int argc, char** argv) {
  seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
  std::mt19937_64 rng(seed);
  check(Graph{});
  int callbacks = 0;
  blueberry::centroid_decomposition_thirds(
      Graph{}, [&](const auto&, const auto&, const auto&) { ++callbacks; });
  blueberry::centroid_decomposition_thirds(
      Graph(1), [&](const auto&, const auto&, const auto&) { ++callbacks; });
  require(callbacks == 0, Graph{}, "thirds-empty-callbacks", 0, callbacks);
  for (int trial = 0; trial < 240; ++trial) {
    const int n = 1 + static_cast<int>(rng() % 48);
    Graph g(n);
    auto add = [&](int u, int v) {
      g[u].push_back(v);
      g[v].push_back(u);
    };
    switch (trial % 6) {
      case 0:
        for (int v = 1; v < n; ++v) add(v - 1, v);
        break;
      case 1:
        for (int v = 1; v < n; ++v) add(0, v);
        break;
      case 2:
        for (int v = 1; v < n; ++v) add((v - 1) / 2, v);
        break;
      case 3:
        for (int v = 1; v < n; ++v) add(static_cast<int>(rng() % v), v);
        break;
      case 4: {
        std::vector<int> degree(n, 1), code;
        for (int i = 0; i + 2 < n; ++i) {
          int v = static_cast<int>(rng() % n);
          code.push_back(v);
          ++degree[v];
        }
        std::priority_queue<int, std::vector<int>, std::greater<int>> leaves;
        for (int v = 0; v < n; ++v)
          if (degree[v] == 1) leaves.push(v);
        for (int v : code) {
          int leaf = leaves.top();
          leaves.pop();
          add(leaf, v);
          if (--degree[v] == 1) leaves.push(v);
        }
        if (n > 1) {
          int u = leaves.top();
          leaves.pop();
          add(u, leaves.top());
        }
        break;
      }
      default:
        for (int v = 1; v < n; ++v)
          add(v % 2 ? v - 1 : static_cast<int>(rng() % v), v);
        break;
    }
    check(relabel(g, rng));
  }
  for (int n : {255, 256, 1000, 2000}) {
    Graph path(n), star(n);
    for (int v = 1; v < n; ++v) {
      path[v - 1].push_back(v);
      path[v].push_back(v - 1);
      star[0].push_back(v);
      star[v].push_back(0);
    }
    check(relabel(path, rng));
    check(relabel(star, rng));
  }
}
