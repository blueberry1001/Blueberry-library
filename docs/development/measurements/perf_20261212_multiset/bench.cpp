#include "blueberry/data-structure/ordered-multiset.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <random>
#include <utility>
#include <vector>

using I = long long;
I op(I a, I b) { return a + b; }
I e() { return 0; }
using Tree = blueberry::OrderedMultiset<I, op, e>;

struct Request { int l, r, pos; I key; };

void suite(int n, int q, std::mt19937_64& rng) {
  std::vector<I> values(n), sorted(n), repeated(n);
  for (int i = 0; i < n; ++i) {
    values[i] = (rng() % 500000000) * 2;
    sorted[i] = 2LL * i;
    repeated[i] = values[i] % 16;
  }
  std::vector<Request> req(q);
  for (auto& t : req) {
    t.l = rng() % n;
    t.r = rng() % n;
    if (t.r < t.l) std::swap(t.r, t.l);
    ++t.r;
    t.pos = rng() % n;
    t.key = (rng() % 500000000) * 2;
  }
  auto run = [&](const char* label, const auto& initial, auto f) {
    auto state = initial;
    auto start = std::clock();
    Tree tree;
    for (I value : initial) tree.insert(value);
    auto built = std::clock();
    std::uint64_t hash = 0;
    auto take = [&](I x) { hash = hash * 1000003 + x; };
    for (const auto& t : req) f(tree, state, t, take);
    auto done = std::clock();
    if (start == -1 || built == -1 || done == -1) std::exit(2);
    take(tree.size());
    take(tree.all_prod());
    for (int i = 0; i < tree.size(); i += std::max(1, n / 1024)) take(tree.kth(i).value());
    std::printf("%d %d %s %.6f %.6f %.6f %llu\n", n, q, label, 1000.0*(built-start)/CLOCKS_PER_SEC,
                1000.0*(done-built)/CLOCKS_PER_SEC, 1000.0*(done-start)/CLOCKS_PER_SEC,
                static_cast<unsigned long long>(hash));
  };
  auto replace = [](Tree& tree, auto& state, const Request& t, auto take) {
    take(tree.erase(state[t.pos]));
    tree.insert(state[t.pos] = t.key);
    take(tree.kth(tree.size() / 2).value());
  };
  run("replace", values, replace);
  run("duplicates", repeated, [](Tree& tree, auto& state, const Request& t, auto take) {
    take(tree.erase(state[t.pos]));
    tree.insert(state[t.pos] = t.key % 16);
    take(tree.rank(t.key % 16));
  });
  run("bounds", values, [](Tree& tree, auto& state, const Request& t, auto take) {
    switch ((t.key >> 1) % 5) {
      case 0: take(tree.erase(state[t.pos])); tree.insert(state[t.pos] = t.key); break;
      case 1: take(tree.lower_bound(t.key).value_or(-1)); break;
      case 2: take(tree.upper_bound(t.key).value_or(-1)); break;
      case 3: take(tree.floor(t.key).value_or(-1)); break;
      default: take(tree.contains(t.pos % 2 ? state[t.pos] : t.key + 1));
    }
  });
  run("range", values, [](Tree& tree, auto&, const Request& t, auto take) {
    if (t.key & 2) { tree.erase_kth(t.pos); tree.insert(t.key); }
    else take(tree.prod(t.l, t.r));
  });
  run("short", sorted, [](Tree& tree, auto&, const Request& t, auto take) {
    take(tree.prod(t.l, std::min(t.r, t.l + 8)));
  });
  run("miss", values, [](Tree& tree, auto&, const Request& t, auto take) { take(tree.erase(t.key + 1)); });
  run("extremes", values, [](Tree& tree, auto&, const Request& t, auto take) {
    int k = t.key & 2 ? 0 : tree.size() - 1;
    take(tree.kth(k).value());
    tree.erase_kth(k);
    tree.insert(t.key);
  });
  run("kth", values, [](Tree& tree, auto&, const Request& t, auto take) { take(tree.kth(t.pos).value()); });
}
int main(int argc, char** argv) {
  if (argc != 2) return 1;
  std::mt19937_64 rng(std::strtoull(argv[1], nullptr, 10));
  suite(31, 30000, rng);
  suite(4096, 50000, rng);
  suite(100003, 100000, rng);
}
