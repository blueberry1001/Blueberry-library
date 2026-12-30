#include "blueberry/data-structure/segment-tree.hpp"
#include <algorithm>
#include <ctime>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace std;
using U = uint64_t;
using Affine = pair<U, U>;
constexpr U mod = 998244353;
Affine compose(Affine l, Affine r) {
  return {r.first * l.first % mod, (r.first * l.second + r.second) % mod};
}
U digest(U x) { return x; }
U digest(Affine f) { return f.first * mod + f.second; }

template<class S, class Op, class Gen>
void run(string type, int n, int q, Op op, S id, Gen gen) {
  mt19937 rng(20261212);
  vector<S> a(n);
  for (S& x : a) x = gen(rng());
  for (string mode : {"random", "mixed", "short", "prefix", "aligned", "ends", "empty", "single", "updates"}) {
    vector<pair<int, int>> queries(q);
    for (auto& [l, r] : queries) {
      l = rng() % (n + 1);
      r = rng() % (n + 1);
      if (l > r) swap(l, r);
      if (mode == "short") r = min(n, l + int(rng() % 9));
      if (mode == "prefix") l = 0;
      if (mode == "aligned") l &= -8, r &= -8;
      if (mode == "ends") l = 0, r = n;
      if (mode == "empty") r = l;
      if (mode == "single") l = rng() % n, r = l + 1;
      if (mode == "updates" || (mode == "mixed" && rng() % 2)) l = rng() % n, r = -1;
    }
    U result = 0;
    auto t0 = clock();
    blueberry::SegmentTree<S, Op> tree(a, op, id);
    auto t1 = clock();
    U i = 0;
    for (auto [l, r] : queries) {
      if (r < 0) tree.set(l, gen(++i * 123456789ULL + l));
      else result = result * 31 + digest(tree.prod(l, r));
    }
    result ^= digest(tree.all_prod());
    auto t2 = clock();
    cout << type << ' ' << n << ' ' << q << ' ' << mode << ' ' << result << ' '
         << (t1 - t0) * 1e3 / CLOCKS_PER_SEC << ' '
         << (t2 - t1) * 1e3 / CLOCKS_PER_SEC << '\n';
  }
}

int main(int argc, char** argv) {
  int q = argc > 1 ? atoi(argv[1]) : 200000;
  for (int n : {31, 4096, 200003}) {
    run("sum", n, q, plus<U>{}, U{}, [](U x) { return x; });
    run("affine", n, q, [](Affine l, Affine r) { return compose(l, r); },
        Affine{1, 0}, [](U x) { return Affine{x % mod, (x * 31 + 1) % mod}; });
  }
}
