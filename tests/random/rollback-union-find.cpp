#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
#include "blueberry/data-structure/rollback-union-find.hpp"

namespace {
unsigned long long seed = 1;
long long step = -1;

[[noreturn]] void fail(const char* what) {
  std::cerr << "seed=" << seed << " step=" << step << " operation=" << what << '\n';
  std::exit(1);
}

void check(bool ok, const char* what) {
  if (!ok) fail(what);
}

// labels[v] is a canonical group id; history[k] is the partition after k merges.
void verify(const blueberry::RollbackUnionFind& uf,
            const std::vector<std::vector<int>>& history, int snapshot) {
  const int n = uf.size();
  const auto& labels = history.back();
  check(uf.state() == static_cast<int>(history.size()) - 1, "state");
  check(0 <= snapshot, "snapshot model");
  int components = 0;
  for (int v = 0; v < n; ++v) {
    components += labels[v] == v;
    check(uf.leader(v) == uf.leader(labels[v]), "leader canonical");
    check(uf.same(v, labels[v]), "same canonical");
    const int size = static_cast<int>(
        std::count(labels.begin(), labels.end(), labels[v]));
    check(uf.component_size(v) == size, "component_size");
    check(uf.comp_size(v) == size, "comp_size");
    for (int u = 0; u < n; ++u)
      check(uf.same(u, v) == (labels[u] == labels[v]), "same");
  }
  check(uf.components() == components, "components");
}

void fixed_cases() {
  blueberry::RollbackUnionFind empty(0);
  check(empty.size() == 0 && empty.components() == 0 && empty.state() == 0,
        "empty");
  empty.rollback();
  empty.rollback(0);
  check(empty.state() == 0, "empty rollback");

  blueberry::RollbackUnionFind uf(3);
  // rollback() before snapshot() returns to the initial state.
  check(uf.merge(0, 1), "merge");
  check(!uf.merge(0, 1), "no-op merge");
  check(uf.state() == 2, "no-op merge consumes history");
  uf.undo();
  check(uf.state() == 1 && uf.components() == 2 && uf.same(0, 1),
        "undo no-op merge");
  uf.rollback();
  check(uf.state() == 0 && uf.components() == 3 && !uf.same(0, 1),
        "rollback before snapshot");

  // snapshot() overwrites the previous snapshot.
  uf.merge(0, 1);
  uf.snapshot();
  uf.merge(1, 2);
  uf.snapshot();
  uf.merge(0, 2);
  uf.rollback();
  check(uf.state() == 2 && uf.components() == 1, "snapshot overwrite");
  uf.undo();
  check(uf.state() == 1 && uf.components() == 2 && !uf.same(0, 2),
        "undo after rollback");

  const blueberry::RollbackUnionFind& view = uf;
  check(view.size() == 3 && view.leader(0) == view.leader(1) &&
            view.comp_size(0) == 2,
        "const access");

  const int n = 200000;
  blueberry::RollbackUnionFind chain(n);
  for (int v = 1; v < n; ++v) check(chain.merge(v - 1, v), "chain merge");
  check(chain.components() == 1 && chain.comp_size(0) == n, "chain");
  chain.rollback(0);
  check(chain.state() == 0 && chain.components() == n, "chain rollback");
}
}  // namespace

int main(int argc, char** argv) {
  seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20261222ULL;
  std::mt19937_64 rng(seed);
  fixed_cases();

  for (int trial = 0; trial < 200; ++trial) {
    const int n = 1 + static_cast<int>(rng() % 24);
    blueberry::RollbackUnionFind uf(n);
    std::vector<int> initial(n);
    std::iota(initial.begin(), initial.end(), 0);
    std::vector<std::vector<int>> history{initial};
    int snapshot = 0;
    verify(uf, history, snapshot);
    for (step = 0; step < 500; ++step) {
      const int op = static_cast<int>(rng() % 10);
      if (op < 5) {
        const int u = static_cast<int>(rng() % n);
        const int v = static_cast<int>(rng() % n);
        auto next = history.back();
        const bool expected = next[u] != next[v];
        check(uf.merge(u, v) == expected, "merge result");
        if (expected) {
          const int from = next[v], to = next[u];
          for (int& label : next)
            if (label == from) label = to;
        }
        history.push_back(std::move(next));
      } else if (op == 5 && uf.state() > 0) {
        uf.undo();
        history.pop_back();
      } else if (op == 6) {
        const int target =
            static_cast<int>(rng() % (history.size()));
        uf.rollback(target);
        history.resize(target + 1);
      } else if (op == 7) {
        uf.snapshot();
        snapshot = uf.state();
      } else if (op == 8 && snapshot <= uf.state()) {
        uf.rollback();
        history.resize(snapshot + 1);
      } else {
        continue;
      }
      verify(uf, history, snapshot);
    }
  }
  step = -1;
  return 0;
}
