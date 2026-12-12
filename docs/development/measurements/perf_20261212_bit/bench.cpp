#include "blueberry/data-structure/fenwick-tree.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <random>
#include <vector>

template<class T>
void measure(int n, int q, std::mt19937& rng) {
  using Tree = blueberry::FenwickTree<T>;
  std::vector<T> values(n);
  for (auto& v : values) v = int(rng() % 32);
  std::vector<int> pos(q), random(q), right(q);
  std::vector<T> delta(q);
  for (int i = 0; i < q; ++i) {
    random[i] = rng() % n;
    right[i] = rng() % n;
    delta[i] = int(rng() % 31) - 15;
  }
  auto run = [&](const char* name, auto f) {
    Tree fw(values);
    auto start = std::clock();
    std::uint64_t h = f(fw);
    auto end = std::clock();
    if (start == -1 || end == -1) std::exit(2);
    for (int i = 0; i < n; ++i) h = h * 1000003 + fw.get(i);
    std::printf("%d %zu %s %.6f %llu\n", n, sizeof(T), name,
                1000.0 * (end - start) / CLOCKS_PER_SEC, static_cast<unsigned long long>(h));
  };
  auto add = [&](const char* name, auto index) {
    for (int i = 0; i < q; ++i) pos[i] = index(i);
    run(name, [&](Tree& fw) {
      for (int j = 0; j < q; ++j) fw.add(pos[j], delta[j]);
      return 0;
    });
  };
  add("random", [&](int j) { return random[j]; });
  if (sizeof(T) == 8) {
    add("first16", [&](int j) { return random[j] & 15; });
    add("nearby", [&](int j) { return (n / 2 + (random[j] & 15)) % n; });
    add("both_ends", [&](int j) { return random[j] & 1 ? n - 1 : 0; });
    add("first", [](int) { return 0; });
    add("last", [&](int) { return n - 1; });
    add("ascending", [&](int j) { return j % n; });
    add("descending", [&](int j) { return n - 1 - j % n; });
    add("stride", [&](int j) { return int((4093LL * j) % n); });
    add("skew", [&](int j) { return j % 100 ? random[j] & 15 : random[j]; });
  }
  run("unit", [&](Tree& fw) {
    for (int i : random) fw.add(i, 1);
    return 0;
  });
  run("mixed", [&](Tree& fw) {
    std::uint64_t h = 0;
    for (int j = 0; j < q; ++j) {
      if (delta[j] & 1) fw.add(random[j], delta[j]);
      else h += fw.sum(std::min(random[j], right[j]), std::max(random[j], right[j]) + 1);
    }
    return h;
  });
  if (sizeof(T) == 8) {
    run("sum", [&](Tree& fw) {
      std::uint64_t h = 0;
      for (int j = 0; j < q; ++j)
        h += fw.sum(std::min(random[j], right[j]), std::max(random[j], right[j]) + 1);
      return h;
    });
    run("get", [&](Tree& fw) {
      std::uint64_t h = 0;
      for (int i : random) h += fw.get(i);
      return h;
    });
    run("lower_bound", [&](Tree& fw) {
      std::uint64_t h = 0;
      for (int i : random) h += fw.lower_bound(T(i * 16));
      return h;
    });
    run("build", [&](Tree&) {
      std::uint64_t h = 0;
      for (int j = 0; j < 4 * q / n + 1; ++j) h += Tree(values).pref(n - (j % n));
      return h;
    });
  }
}

int main(int argc, char** argv) {
  if (argc < 3) return 1;
  std::mt19937 rng(std::strtoul(argv[1], nullptr, 10));
  const int q = std::atoi(argv[2]);
  if (q < 1 || q > 10000000) return 1;
  for (int n : {31, 4096, 200003, 524288, 1000003}) {
    measure<long long>(n, q, rng);
    measure<int>(n, q, rng);
  }
}
