#include <blueberry/data-structure/fenwick-tree.hpp>
#include <cassert>
#include <cstdlib>
#include <vector>
#include <random>

struct Value {
  long long v = 0;
  void operator+=(const Value& other) { v += other.v; }
  friend Value operator-(Value a, Value b) { return {a.v - b.v}; }
};

int main(int argc, char** argv) {
  std::mt19937_64 rng(argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 4512);
  for (int p = 1; p <= 16384; p *= 2) {
    for (int n = p - 1; n <= p + 1; ++n) {
      std::vector<Value> a(n);
      for (auto& x : a) x.v = int(rng() % 101) - 50;
      blueberry::FenwickTree<Value> built(a), added(n);
      for (int i = n - 1; i >= 0; --i) added.add(i, a[i]);
      assert(built.size() == n && added.size() == n);
      for (int i = 0; i < 256 && n; ++i) {
        int j = i % 3 ? int(rng() % n) : (i % 2 ? n - 1 : 0);
        Value v{int(rng() % 101) - 50};
        built.add(j, v);
        added.add(j, v);
        a[j] += v;
      }
      long long prefix = 0;
      for (int i = 0; i < n; ++i) {
        prefix += a[i].v;
        assert(built.get(i).v == a[i].v && added.get(i).v == a[i].v);
        assert(built.pref(i + 1).v == prefix && added.pref(i + 1).v == prefix);
      }
      assert(built.sum(0, n).v == prefix && added.sum(0, n).v == prefix);
      assert(built.sum(n, n).v == 0 && added.sum(n, n).v == 0);
    }
  }
}
