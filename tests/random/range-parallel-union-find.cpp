#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

#include "blueberry/data-structure/range-parallel-union-find.hpp"

namespace {

using blueberry::RangeParallelUnionFind;

void require(bool ok, const char* what) {
  if (!ok) {
    std::cerr << "FAIL: " << what << '\n';
    std::exit(1);
  }
}

struct Oracle {
  std::vector<int> label;
  explicit Oracle(int n = 0) : label(n) { std::iota(label.begin(), label.end(), 0); }
  void merge_pair(int a, int b) {
    const int from = label[b];
    const int to = label[a];
    for (int& value : label) {
      if (value == from) value = to;
    }
  }
  void range_merge(int a, int b, int length) {
    for (int i = 0; i < length; ++i) merge_pair(a + i, b + i);
  }
  int components() const {
    std::vector<int> unique = label;
    std::sort(unique.begin(), unique.end());
    unique.erase(std::unique(unique.begin(), unique.end()), unique.end());
    return static_cast<int>(unique.size());
  }
};

void check_against(RangeParallelUnionFind& uf, const Oracle& oracle, const char* what) {
  const int n = static_cast<int>(oracle.label.size());
  const RangeParallelUnionFind& const_uf = uf;
  require(const_uf.size() == n, what);
  require(const_uf.components() == oracle.components(), what);
  for (int i = 0; i < n; ++i) {
    const int expected_size = static_cast<int>(
        std::count(oracle.label.begin(), oracle.label.end(), oracle.label[i]));
    require(uf.comp_size(i) == expected_size, what);
    require(uf.leader(uf.leader(i)) == uf.leader(i), what);
    for (int j = 0; j < n; ++j) {
      require(uf.same(i, j) == (oracle.label[i] == oracle.label[j]), what);
    }
  }
}

void fixed_cases() {
  RangeParallelUnionFind empty;
  const RangeParallelUnionFind& const_empty = empty;
  require(const_empty.size() == 0 && const_empty.components() == 0, "default empty");
  int callbacks = 0;
  empty.range_merge(0, 0, 0, [&](int, int) { ++callbacks; });
  require(callbacks == 0 && empty.components() == 0, "empty zero-length merge");

  RangeParallelUnionFind uf(6);
  Oracle oracle(6);
  check_against(uf, oracle, "initial singletons");

  std::vector<std::pair<int, int>> seen;
  uf.merge(0, 1, [&](int keep, int drop) { seen.emplace_back(keep, drop); });
  oracle.merge_pair(0, 1);
  require(seen.size() == 1, "merge callback fires once");
  require(seen[0].first != seen[0].second, "callback keep != drop");
  require(uf.leader(0) == seen[0].first && uf.leader(1) == seen[0].first,
          "callback keep is the new leader");
  check_against(uf, oracle, "after single merge");

  seen.clear();
  uf.merge(1, 0, [&](int keep, int drop) { seen.emplace_back(keep, drop); });
  uf.merge(0, 0, [&](int keep, int drop) { seen.emplace_back(keep, drop); });
  require(seen.empty(), "no callback for same-component merge");
  check_against(uf, oracle, "same-component merge is a no-op");

  uf.merge(2, 3);
  oracle.merge_pair(2, 3);
  uf.range_merge(0, 0, 6);
  oracle.range_merge(0, 0, 6);
  uf.range_merge(6, 6, 0);
  check_against(uf, oracle, "plain merge and self range");

  RangeParallelUnionFind copied = uf;
  Oracle copied_oracle = oracle;
  uf.range_merge(0, 2, 2);
  oracle.range_merge(0, 2, 2);
  check_against(uf, oracle, "original after divergent merge");
  check_against(copied, copied_oracle, "copy unaffected by original");
  copied.range_merge(4, 5, 1);
  copied_oracle.range_merge(4, 5, 1);
  check_against(copied, copied_oracle, "copy after its own merge");
  check_against(uf, oracle, "original unaffected by copy");

  RangeParallelUnionFind assigned(2);
  assigned = copied;
  check_against(assigned, copied_oracle, "copy assignment");
  auto self_assign = [](RangeParallelUnionFind& dst, const RangeParallelUnionFind& src) {
    dst = src;
  };
  self_assign(assigned, assigned);
  check_against(assigned, copied_oracle, "self copy assignment");

  RangeParallelUnionFind moved(std::move(assigned));
  check_against(moved, copied_oracle, "move construction");
  assigned = RangeParallelUnionFind(3);
  Oracle three(3);
  check_against(assigned, three, "moved-from reused after reassignment");
  RangeParallelUnionFind move_assigned;
  move_assigned = std::move(moved);
  check_against(move_assigned, copied_oracle, "move assignment");
  moved = RangeParallelUnionFind(1);
  Oracle one(1);
  check_against(moved, one, "move-assigned-from reused after reassignment");
}

void branched_random(std::mt19937_64& rng) {
  for (int n : {0, 1, 2, 3, 5, 8, 16, 17, 33}) {
    RangeParallelUnionFind ufs[2] = {RangeParallelUnionFind(n), RangeParallelUnionFind(n)};
    Oracle oracles[2] = {Oracle(n), Oracle(n)};
    std::vector<int> sums[2] = {std::vector<int>(n, 1), std::vector<int>(n, 1)};
    int callback_count[2] = {0, 0};

    for (int step = 0; step < 400; ++step) {
      const int side = static_cast<int>(rng() % 2);
      const int action = static_cast<int>(rng() % 10);
      if (action == 0) {
        const int from = side;
        const int to = 1 - side;
        if (rng() % 2 == 0) {
          ufs[to] = ufs[from];
        } else {
          RangeParallelUnionFind fresh(ufs[from]);
          ufs[to] = std::move(fresh);
        }
        oracles[to] = oracles[from];
        sums[to] = sums[from];
        callback_count[to] = callback_count[from];
      } else if (n > 0 && action <= 3) {
        const int a = static_cast<int>(rng() % n);
        const int b = static_cast<int>(rng() % n);
        const bool was_same = oracles[side].label[a] == oracles[side].label[b];
        int fired = 0;
        ufs[side].merge(a, b, [&](int keep, int drop) {
          ++fired;
          require(keep != drop, "random merge callback keep != drop");
          sums[side][keep] += sums[side][drop];
        });
        require(fired == (was_same ? 0 : 1), "random merge callback count");
        callback_count[side] += fired;
        oracles[side].merge_pair(a, b);
      } else {
        const int length = static_cast<int>(rng() % (n + 1));
        const int a = static_cast<int>(rng() % (n - length + 1));
        const int b = static_cast<int>(rng() % (n - length + 1));
        const int before = oracles[side].components();
        int fired = 0;
        ufs[side].range_merge(a, b, length, [&](int keep, int drop) {
          ++fired;
          require(keep != drop, "random range callback keep != drop");
          sums[side][keep] += sums[side][drop];
        });
        oracles[side].range_merge(a, b, length);
        require(fired == before - oracles[side].components(),
                "range callback fires once per merged component");
        callback_count[side] += fired;
      }
      for (int s = 0; s < 2; ++s) {
        check_against(ufs[s], oracles[s], "branched instances match oracles");
        require(callback_count[s] == n - ufs[s].components(),
                "total callbacks == merged components");
        for (int i = 0; i < n; ++i) {
          require(sums[s][ufs[s].leader(i)] == ufs[s].comp_size(i),
                  "callback-maintained component sums");
        }
      }
    }
  }
}

}  
int main(int argc, char** argv) {
  const auto seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
  std::mt19937_64 rng(seed);
  fixed_cases();
  branched_random(rng);
  return 0;
}
