#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>
#include "blueberry/math/linear-recurrence.hpp"
using namespace std;

template<class Mint>
void run(uint64_t seed) {
  mt19937_64 rng(seed);
  for (int d : {59, 60, 61, 63, 64, 65, 119, 120, 121, 127, 128, 129, 255, 256, 257}) {
    vector<Mint> a(d), c(d);
    for (auto& x : a) x = rng();
    for (auto& x : c) x = rng();
    c.back() = -1;
    auto check = [&](uint64_t k, Mint expected) {
      const auto actual = blueberry::linear_recurrence_kth(a, c, k);
      if (actual == expected) return;
      cerr << "seed=" << seed << " mod=" << Mint::mod() << " d=" << d << " k=" << k
           << " expected=" << expected.val() << " actual=" << actual.val() << '\n';
      exit(1);
    };
    check(d - 1, a.back());
    if ((Mint::mod() - 1) % bit_ceil(2u * d + 1)) continue;
    auto v = a;
    for (int i = d; i <= 4 * d + 1; ++i) {
      Mint x = 0;
      for (int j = 0; j < d; ++j) x += c[j] * v[i - j - 1];
      v.push_back(x);
    }
    for (int k : {d, d + 1, 2 * d - 1, 2 * d, 4 * d + 1}) check(k, v[k]);
    fill(c.begin(), c.end(), Mint(0));
    c.back() = 5;
    for (uint64_t k : {uint64_t(rng()), UINT64_MAX - 1, UINT64_MAX})
      check(k, a[k % d] * c.back().pow((k / d) % (Mint::mod() - 1)));
  }
}

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 20261212;
  run<atcoder::modint998244353>(seed);
  run<atcoder::static_modint<257>>(seed);
}
