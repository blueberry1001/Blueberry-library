#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <random>
#include <vector>
#include <blueberry/data-structure/fenwick-tree.hpp>

using namespace std;
using Tree = blueberry::FenwickTree<long long>;

int main(int argc, char** argv) {
  const int q = argc > 1 ? atoi(argv[1]) : 300000;
  mt19937 rng(4512);
  for (int n : {31, 4096, 200003, 524288}) {
    vector<long long> a(n);
    for (auto& x : a) x = rng() % 100;
    auto run = [&](const char* name, auto f) {
      auto start = clock();
      auto hash = f();
      auto us = (clock() - start) * 1e6 / CLOCKS_PER_SEC;
      printf("%d %s %.2f %lld\n", n, name, us, hash);
    };
    run("build", [&] {
      long long hash = 0;
      for (int i = 0; i < 8 * q / n + 1; ++i) hash += Tree(a).pref(n - i % n);
      return hash;
    });
    struct Query { int i, l, r, v; };
    vector<Query> ops(q);
    for (auto& [i, l, r, v] : ops) {
      i = rng() % n;
      l = rng() % (n + 1);
      r = rng() % (n + 1);
      if (l > r) swap(l, r);
      v = int(rng() % 1001) - 500;
    }
    Tree tree(a);
    run("update", [&] {
      for (auto x : ops) tree.add(x.i, x.v);
      return tree.pref(n);
    });
    run("cluster", [&] {
      for (auto x : ops) tree.add(x.i % 16, x.v);
      return tree.pref(n);
    });
    run("edges", [&] {
      for (auto x : ops) tree.add(x.i % 2 ? 0 : n - 1, x.v);
      return tree.pref(n);
    });
    run("mixed", [&] {
      long long hash = 0;
      for (auto x : ops)
        if (x.v & 1) tree.add(x.i, x.v);
        else hash += tree.sum(x.l, x.r);
      return hash;
    });
    run("sum", [&] {
      long long hash = 0;
      for (auto x : ops) hash += tree.sum(x.l, x.r);
      return hash;
    });
  }
}
