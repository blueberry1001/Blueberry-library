#include "blueberry/data-structure/segment-tree.hpp"
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <random>
#include <vector>

using namespace std;
struct Affine {
  uint32_t a, b;
  Affine(uint32_t x, uint32_t y) : a(x), b(y) {}
  bool operator==(const Affine&) const = default;
};

int main(int argc, char** argv) {
  const char* env = getenv("BLUEBERRY_RANDOM_SEED");
  unsigned seed = argc > 1 ? strtoul(argv[1], nullptr, 10) : env ? strtoul(env, nullptr, 10) : 20261212;
  mt19937 rng(seed);
  auto compose = [](Affine f, Affine g) { return Affine(g.a * f.a, g.a * f.b + g.b); };
  const Affine id(1, 0);
  for (int n = 0; n <= 130; ++n) {
    vector<Affine> a(n, id);
    for (auto& x : a) x = Affine(rng() | 1, rng());
    blueberry::SegmentTree tree(a, compose, id);
    for (int pass = 0; pass < 3; ++pass) {
      if (pass && n) {
        int p = rng() % n;
        a[p] = Affine(rng() | 1, rng());
        tree.set(p, a[p]);
        assert(tree.get(p) == a[p]);
      }
      for (int l = 0; l <= n; ++l) {
        Affine expected = id;
        for (int r = l; r <= n; ++r) {
          assert(tree.prod(l, r) == expected);
          assert(tree.product(l, r) == expected);
          if (r < n) expected = compose(expected, a[r]);
        }
        if (!l) assert(tree.all_prod() == expected);
      }
    }
  }
}
