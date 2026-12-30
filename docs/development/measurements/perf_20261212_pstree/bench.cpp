#include "blueberry/data-structure/persistent-segment-tree.hpp"
#include <algorithm>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <random>
#include <string>
#include <vector>

struct Request { int version, l, r, p; std::uint64_t x; };

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  const std::string mode = argv[1];
  const int n = std::atoi(argv[2]), q = std::atoi(argv[3]);
  if (n <= 0 || q <= 0) return 1;
  std::mt19937_64 rng(std::strtoull(argv[4], nullptr, 10));
  using U = std::uint64_t;
  using Tree = blueberry::PersistentSegmentTree<U, std::plus<U>>;
  std::vector<U> initial(n == INT_MAX ? 0 : n);
  for (U& x : initial) x = rng();
  const bool linear = mode == "linear";
  const bool point = mode == "point";
  std::vector<Request> req(q);
  int versions = 1;
  for (int i = 0; i < q; ++i) {
    auto& t = req[i];
    t.version = linear ? versions - 1 : int(rng() % versions);
    t.p = rng() % n;
    t.x = rng();
    t.l = rng() % n;
    t.r = int(rng() % n);
    if (t.r < t.l) std::swap(t.l, t.r);
    ++t.r;
    if (mode == "empty") t.r = t.l;
    if (mode == "short") t.r = std::min(t.r, t.l + std::min(n - t.l, 8));
    if (mode == "full" || mode == "prefix") t.l = 0;
    if (mode == "full" || mode == "suffix") t.r = n;
    if (mode == "updates" || (mode != "read" && i % 4 == 0)) {
      ++versions;
      t.l = -1;
    }
  }
  auto start = std::clock();
  Tree tree = n == INT_MAX ? Tree(n, std::plus<U>{}, 0) : Tree(initial, std::plus<U>{}, 0);
  auto built = std::clock();
  U hash = 0;
  for (const auto& t : req) {
    U answer;
    if (t.l == -1) answer = tree.apply(t.version, t.p, t.x);
    else if (point) answer = tree.get(t.version, t.p);
    else answer = tree.prod(t.version, t.l, t.r);
    hash = hash * 1000003 + answer;
  }
  auto end = std::clock();
  if (start == -1 || built == -1 || end == -1 || versions != tree.versions()) return 2;
  for (int i = 0; i < versions; ++i) hash = hash * 1000003 + tree.all_prod(i);
  std::printf("%.6f %.6f %llu\n", 1000.0 * (built - start) / CLOCKS_PER_SEC,
              1000.0 * (end - built) / CLOCKS_PER_SEC, static_cast<unsigned long long>(hash));
}
