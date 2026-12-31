#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>
#include "blueberry/graph/cartesian-tree.hpp"

namespace {
unsigned long long seed = 1;

[[noreturn]] void fail(const char* what, const std::vector<int>& values,
                       const std::vector<int>& parent) {
  std::cerr << "seed=" << seed << " operation=" << what << " values=";
  for (int x : values) std::cerr << x << ',';
  std::cerr << " parent=";
  for (int x : parent) std::cerr << x << ',';
  std::cerr << '\n';
  std::exit(1);
}

void check(bool ok, const char* what, const std::vector<int>& values,
           const std::vector<int>& parent) {
  if (!ok) fail(what, values, parent);
}
void oracle(const std::vector<int>& a, int l, int r, int parent,
            std::vector<int>& p) {
  if (l == r) return;
  int m = l;
  for (int i = l + 1; i < r; ++i)
    if (a[i] < a[m]) m = i;
  p[m] = parent == -1 ? m : parent;
  oracle(a, l, m, m, p);
  oracle(a, m + 1, r, m, p);
}

void verify(const std::vector<int>& a) {
  const int n = static_cast<int>(a.size());
  const auto parent = blueberry::cartesian_tree(a);
  check(static_cast<int>(parent.size()) == n, "size", a, parent);
  std::vector<int> expected(n);
  oracle(a, 0, n, -1, expected);
  check(parent == expected, "oracle", a, parent);
  if (n == 0) return;
  int roots = 0;
  std::vector<std::vector<int>> children(n);
  for (int i = 0; i < n; ++i) {
    check(0 <= parent[i] && parent[i] < n, "parent range", a, parent);
    if (parent[i] == i) {
      ++roots;
    } else {
      check(a[parent[i]] < a[i] ||
                (a[parent[i]] == a[i] && parent[i] < i),
            "heap order", a, parent);
      children[parent[i]].push_back(i);
    }
  }
  check(roots == 1, "unique root", a, parent);
  std::vector<int> inorder;
  std::vector<std::pair<int, std::size_t>> stack;
  int root = 0;
  while (parent[root] != root) ++root;
  stack.emplace_back(root, 0);
  while (!stack.empty()) {
    auto& [v, next] = stack.back();
    std::vector<int> left, right;
    for (int c : children[v]) (c < v ? left : right).push_back(c);
    check(left.size() <= 1 && right.size() <= 1, "binary", a, parent);
    if (next == 0) {
      next = 1;
      if (!left.empty()) stack.emplace_back(left[0], 0);
    } else if (next == 1) {
      next = 2;
      inorder.push_back(v);
      if (!right.empty()) stack.emplace_back(right[0], 0);
    } else {
      stack.pop_back();
    }
  }
  std::vector<int> identity(n);
  std::iota(identity.begin(), identity.end(), 0);
  check(inorder == identity, "inorder", a, parent);
}
struct KeyOnly {
  int key;
  bool operator<(const KeyOnly& other) const { return key < other.key; }
};
}  // namespace

int main(int argc, char** argv) {
  if (argc > 1) seed = std::strtoull(argv[1], nullptr, 10);
  std::mt19937_64 rng(seed);

  verify({});
  verify({42});
  verify({2, 2});
  verify({3, 1, 2});

  for (int trial = 0; trial < 3000; ++trial) {
    const int n = trial % 97;
    std::vector<int> a(n);
    const int spread = trial % 3 == 0 ? 2 : 1000;
    for (int& x : a) x = static_cast<int>(rng() % spread);
    verify(a);
    std::vector<KeyOnly> keys;
    for (int x : a) {
      keys.push_back({x});
    }
    const auto parent = blueberry::cartesian_tree(a);
    if (blueberry::cartesian_tree(keys) != parent)
      fail("key-only type", a, parent);
    std::vector<int> ranks(n);
    std::iota(ranks.begin(), ranks.end(), 0);
    std::sort(ranks.begin(), ranks.end(), [&](int i, int j) {
      return a[i] != a[j] ? a[i] < a[j] : i < j;
    });
    std::vector<int> rank_of(n);
    for (int i = 0; i < n; ++i) rank_of[ranks[i]] = i;
    if (blueberry::cartesian_tree(rank_of) != parent)
      fail("rank relabeling", a, parent);
  }
  const int n = 200000;
  std::vector<int> increasing(n), decreasing(n), constant(n, 7);
  std::iota(increasing.begin(), increasing.end(), 0);
  std::iota(decreasing.rbegin(), decreasing.rend(), 0);
  const auto up = blueberry::cartesian_tree(increasing);
  const auto down = blueberry::cartesian_tree(decreasing);
  const auto flat = blueberry::cartesian_tree(constant);
  for (int i = 0; i < n; ++i) {
    if (up[i] != (i == 0 ? 0 : i - 1)) fail("increasing chain", {}, up);
    if (down[i] != (i + 1 == n ? i : i + 1)) fail("decreasing chain", {}, down);
    if (flat[i] != (i == 0 ? 0 : i - 1)) fail("constant chain", {}, flat);
  }
  return 0;
}
