#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/multipoint-evaluation.hpp"
#include "blueberry/math/polynomial-interpolation.hpp"
#include "blueberry/math/sample-point-shift.hpp"
using mint = atcoder::modint998244353;
mint eval(const std::vector<mint>& f, mint x) {
  mint y = 0;
  for (auto it = f.rbegin(); it != f.rend(); ++it) y = y * x + *it;
  return y;
}
template<class Mint>
void check_interpolation(unsigned seed) {
  std::mt19937 rng(seed);
  for (int n : {0, 1, 2, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1023}) {
    std::vector<Mint> x(n), f(n), y(n);
    const Mint step = n % 2 ? Mint(-1) : Mint(1 + rng() % (Mint::mod() - 1));
    for (int i = 0; i < n; ++i) x[i] = step * i;
    std::shuffle(x.begin(), x.end(), rng);
    for (auto& a : f) a = rng();
    if (n % 2 == 0) std::fill(f.begin() + n / 2, f.end(), Mint(0));
    if (n == 257) std::fill(f.begin(), f.end(), Mint(0));
    for (int i = 0; i < n; ++i)
      for (auto it = f.rbegin(); it != f.rend(); ++it) y[i] = y[i] * x[i] + *it;
    const auto x0 = x, y0 = y;
    if (blueberry::polynomial_interpolation(x, y) != f || x0 != x || y0 != y) {
      std::cerr << "interpolation seed=" << seed << " mod=" << Mint::mod() << " n=" << n << '\n';
      std::exit(1);
    }
  }
}
int main(int argc, char** argv) {
  const unsigned seed = argc > 1 ? std::strtoul(argv[1], nullptr, 10) : 1;
  std::cerr << "seed=" << seed << '\n';
  std::mt19937 rng(seed);
  using small = atcoder::static_modint<12289>;
  for (int n : {1, 2, 59, 60, 61, 64, 65}) {
    auto f = [n](small x) { return (x + 7).pow(n - 1) + 5; };
    std::vector<small> samples(n);
    for (int i = 0; i < n; ++i) samples[i] = f(i);
    for (int m : {0, 1, 60, 61, 64, 65, 66, 193}) {
      for (int start : {0, 1, n - 1, n, -1, -61}) {
        const auto shifted = blueberry::sample_point_shift(samples, small(start), m);
        assert(static_cast<int>(shifted.size()) == m);
        for (int i = 0; i < m; ++i) assert(shifted[i] == f(start + i));
      }
    }
  }
  for (int trial = 0; trial < 180; ++trial) {
    int n = rng() % 180, m = rng() % 200;
    std::vector<mint> f(n), x(m), distinct(n), samples(n);
    for (auto& v : f) v = rng();
    for (auto& v : x) v = rng() % 13;
    const auto actual = blueberry::multipoint_evaluation(f, x);
    for (int i = 0; i < m; ++i) assert(actual[i] == eval(f, x[i]));
    for (int i = 0; i < n; ++i) { distinct[i] = mint(i * 3 + 5); samples[i] = eval(f, distinct[i]); }
    assert(blueberry::polynomial_interpolation(distinct, samples) == f);
    for (int i = 0; i < n; ++i) samples[i] = eval(f, mint(i));
    for (mint start : {mint(0), mint(n / 2), mint(n), mint(1000), mint(-50), mint(-1)}) {
      const auto shifted = blueberry::sample_point_shift(samples, start, m);
      for (int i = 0; i < m; ++i) assert(shifted[i] == eval(f, start + mint(i)));
    }
  }
  check_interpolation<mint>(seed);
  check_interpolation<atcoder::static_modint<12289>>(seed);
}
