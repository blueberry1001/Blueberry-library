#include "blueberry/data-structure/offline-fenwick-tree-2d.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <random>
#include <string>
#include <utility>
#include <vector>

using I = long long;
using Tree = blueberry::OfflineFenwickTree2D<I>;
using Point = std::pair<I, I>;
struct Query { I l, d, r, u; int pos, delta; };
int main(int argc, char** argv) {
  if (argc != 3) return 1;
  std::mt19937_64 rng(std::strtoull(argv[1], nullptr, 10));
  int q = std::atoi(argv[2]);
  if (q < 1 || q > 1000000) return 1;
  for (int n : {31, 4096, 100003}) {
    for (std::string kind : {"uniform", "sorted", "x8", "y8", "duplicates", "one_x"}) {
      if (n < 100003 && kind != "uniform" && kind != "duplicates") continue;
      std::vector<Point> points;
      points.reserve(n);
      auto coord = [&]() -> I { return rng() % 1000000000; };
      auto make = [&]() -> Point {
        I x = coord(), y = coord();
        if (kind == "x8") x %= 8;
        if (kind == "y8") y %= 8;
        if (kind == "duplicates") { x %= 16; y %= 16; }
        if (kind == "one_x") x = 0;
        return {x, y};
      };
      for (int i = 0; i < n; ++i) points.push_back(make());
      if (kind == "sorted") std::sort(points.begin(), points.end());
      std::vector<Query> queries(q);
      for (auto& t : queries) {
        auto [x, y] = make();
        auto [a, b] = make();
        t = {std::min(x, a), std::min(y, b), std::max(x, a) + 1, std::max(y, b) + 1,
             int(rng() % points.size()), int(rng() % 2001) - 1000};
      }
      auto measure = [&](const char* op, auto f) {
        auto start = std::clock();
        std::uint64_t result = f();
        auto end = std::clock();
        if (start == -1 || end == -1) std::exit(2);
        std::printf("%d %s %s %.6f %llu\n", n, kind.c_str(), op,
                    1000.0 * (end - start) / CLOCKS_PER_SEC, static_cast<unsigned long long>(result));
      };
      measure("build", [&] {
        std::uint64_t h = 0;
        for (int i = 0; i < std::max(1, 16000/n); ++i) h += Tree(points).size();
        return h;
      });
      Tree tree(points);
      auto add = [&](const Query& t) {
        auto [x, y] = points[t.pos];
        tree.add(x, y, t.delta);
      };
      measure("add", [&] {
        for (auto& t : queries) add(t);
        return tree.pref(1000000001, 1000000001);
      });
      measure("pref", [&] {
        std::uint64_t h = 0;
        for (auto& t : queries) h = h * 1000003 + tree.pref(t.r, t.u);
        return h;
      });
      measure("sum", [&] {
        std::uint64_t h = 0;
        for (auto& t : queries) h = h * 1000003 + tree.sum(t.l, t.d, t.r, t.u);
        return h;
      });
      measure("mixed", [&] {
        std::uint64_t h = 0;
        for (auto& t : queries) {
          if (t.delta % 2) add(t);
          else h = h * 1000003 + tree.sum(t.l, t.d, t.r, t.u);
        }
        return h;
      });
    }
  }
}
