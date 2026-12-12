#include "blueberry/data-structure/persistent-array.hpp"
#include "blueberry/data-structure/persistent-union-find.hpp"
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <random>
#include <string>
#include <vector>

struct Request { int version, a, b, previous; };

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  const std::string mode = argv[1];
  const int n = std::atoi(argv[2]), q = std::atoi(argv[3]);
  std::mt19937_64 rng(std::strtoull(argv[4], nullptr, 10));
  if (n < 0 || q <= 0) return 1;
  const bool branch = mode == "branch" || mode == "sparse" || mode == "uf_branch";
  const bool dense = mode == "read" || mode == "vector";
  const bool united = mode.starts_with("uf_");
  std::vector<int> values(dense ? n : 0);
  for (auto& v : values) v = int(rng() % INT_MAX);
  std::vector<Request> req(q);
  for (int i = 0; i < q; ++i) {
    auto index = [&]() { return n ? int(rng() % n) : 0; };
    int a = mode == "hot" ? 0 : index();
    int b = mode == "uf_self" || mode == "hot" ? a : index();
    if (mode == "uf_deep") {
      const int step = (i + 1) & -(i + 1);
      a = i + 1 - step;
      b = i + 1;
    }
    req[i] = {branch ? int(rng() % (i + 1)) : i, a, b, int(rng() % (i + 1))};
  }
  std::uint64_t hash = 0;
  auto take = [&](int x) { hash = hash * 1000003 + std::uint32_t(x); };
  auto start = std::clock();
  auto report = [&](std::clock_t built) {
    auto end = std::clock();
    if (start == -1 || built == -1 || end == -1) std::exit(2);
    std::printf("%.6f %.6f %llu\n", 1000.0 * (built - start) / CLOCKS_PER_SEC,
                1000.0 * (end - built) / CLOCKS_PER_SEC, static_cast<unsigned long long>(hash));
  };
  if (united) {
    blueberry::PersistentUnionFind uf(n);
    auto built = std::clock();
    for (auto t : req) take(uf.merge(t.version, t.a, t.b));
    for (auto t : req) {
      const int v = branch ? t.previous : q;
      take(uf.same(v, t.a, t.b));
      take(uf.leader(v, t.a));
    }
    report(built);
  } else {
    using Array = blueberry::PersistentArray<int>;
    Array tree = dense ? Array(values) : Array(n, -1);
    auto built = std::clock();
    for (auto t : req) {
      if (!n) take(tree.fork(t.version));
      else if (mode == "read") take(tree.get(0, t.b));
      else {
        int v = tree.set(t.version, t.a, t.previous);
        take(tree.get(v, t.a));
        take(tree.get(t.previous, t.b));
      }
    }
    report(built);
  }
}
