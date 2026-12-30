#include "blueberry/data-structure/persistent-segment-tree.hpp"
#include <cstdlib>
#include <random>
#include <vector>

struct Value {
  int x;
  explicit Value(int n) : x(n) {}
  explicit Value(const Value&) = delete;
  Value(const volatile Value& v) : x(v.x) {}
  Value(Value&&) noexcept = default;
};

struct Add {
  Value operator()(const Value& a, const Value& b) const { return Value(a.x + b.x); }
  Value operator()(Value&& a, Value&& b) const { return Value(a.x + b.x); }
  Value operator()(Value&&, const Value&) const = delete;
  Value operator()(const Value&, Value&&) const = delete;
};

int main(int argc, char** argv) {
  const char* env_seed = std::getenv("BLUEBERRY_RANDOM_SEED");
  const unsigned long seed = argc > 1 ? std::strtoul(argv[1], nullptr, 10)
                           : env_seed ? std::strtoul(env_seed, nullptr, 10) : 1UL;
  std::mt19937 rng(seed);
  for (int n : {0, 1, 2, 7, 8, 9, 31, 32, 33}) {
    std::vector<Value> a;
    for (int i = 0; i < n; ++i) a.emplace_back(int(rng() % 1001) - 500);
    blueberry::PersistentSegmentTree tree(a, Add{}, Value(0));
    for (int l = 0; l <= n; ++l) {
      int sum = 0;
      for (int r = l; r <= n; ++r) {
        if (tree.prod(0, l, r).x != sum) std::abort();
        if (r < n) sum += a[r].x;
      }
      if (l < n && tree.get(0, l).x != a[l].x) std::abort();
    }
  }
  auto max_value = [](const Value& a, const Value& b) -> const Value& {
    return a.x > b.x ? a : b;
  };
  blueberry::PersistentSegmentTree tree(8, max_value, Value(0));
  int a = tree.set(0, 1, Value(3));
  int b = tree.apply(a, 6, Value(5));
  if (tree.prod(0, 1, 7).x != 0 || tree.prod(a, 1, 7).x != 3 ||
      tree.prod(b, 1, 7).x != 5 || tree.get(b, 1).x != 3) std::abort();
}
