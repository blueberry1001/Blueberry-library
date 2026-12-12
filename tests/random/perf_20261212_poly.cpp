#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include "blueberry/math/formal-power-series.hpp"
using namespace std;

template<class Mint>
void run(unsigned long long seed) {
  using FPS = blueberry::FPS<Mint>;
  mt19937_64 rng(seed);
  auto mul = [](const FPS& a, const FPS& b, int n) {
    FPS c(n);
    for (int i = 0; i < min<int>(n, a.size()); ++i)
      for (int j = 0; j < min<int>(n - i, b.size()); ++j) c[i + j] += a[i] * b[j];
    return c;
  };
  for (int n : {1, 7, 8, 9, 15, 16, 17, 31, 32, 33, 59, 60, 61, 63, 64, 65,
                80, 81, 96, 97, 127, 128, 129, 144, 145, 192, 193, 255, 256, 257, 511, 512, 513}) {
    for (int m : {2, n / 2 + 1, n + 11}) {
      auto check = [&](const char* op, const FPS& expected, const FPS& actual) {
        if (expected == actual) return;
        cerr << "seed=" << seed << " mod=" << Mint::mod() << " n=" << n << " m=" << m << " op=" << op;
        cerr << " expected=";
        for (auto x : expected) cerr << x.val() << ',';
        cerr << " actual=";
        for (auto x : actual) cerr << x.val() << ',';
        cerr << '\n';
        exit(1);
      };
      FPS f(m), e(n), q(n);
      for (auto& x : f) x = rng();
      for (auto& x : q) x = rng();
      f[0] = 0;
      e[0] = 1;
      for (int i = 1; i < n; ++i) {
        for (int j = 1; j <= i && j < m; ++j) e[i] += Mint(j) * f[j] * e[i - j];
        e[i] /= Mint(i);
      }
      check("exp", e, f.exp(n));
      f[0] = 1;
      FPS logarithm(n);
      for (int i = 1; i < n; ++i) {
        for (int j = 1; j < i && j < m; ++j) logarithm[i] -= f[j] * Mint(i - j) * logarithm[i - j];
        logarithm[i] /= Mint(i);
        if (i < m) logarithm[i] += f[i];
      }
      check("log", logarithm, f.log(n));
      f[0] = -2;
      FPS inv(n);
      inv[0] = f[0].inv();
      for (int i = 1; i < n; ++i) {
        for (int j = 1; j <= i && j < m; ++j) inv[i] -= f[j] * inv[i - j];
        inv[i] *= inv[0];
      }
      check("inv", inv, f.inv(n));
      f.back() = -1;
      if (m <= n) q.back() = 0;
      auto a = mul(f, q, n + m - 1);
      if (m > 1) a[0] += 3;
      f.resize(m + 2);
      auto [quotient, remainder] = a.div_mod(f);
      check("quotient", q, quotient);
      check("remainder", m > 1 ? FPS{3} : FPS{}, remainder);

      int shift = m > n ? 0 : n / 4;
      for (int i = 0; i < shift; ++i) q[i] = 0;
      q[shift] = -2;
      auto square = mul(q, q, n + shift);
      auto root = square.sqrt(n);
      if (root.size() == q.size() && root[shift] == Mint(2)) root = -root;
      check("sqrt", q, root);
      check("sqrt_with", q, square.sqrt_with([](Mint x) { return x == Mint(4) ? Mint(-2) : Mint(1); }, n));
      check("pow", mul(q, square, n), q.pow(3, n));
    }
  }
}

int main(int argc, char** argv) {
  const auto seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 20261212;
  run<atcoder::modint998244353>(seed);
  run<atcoder::static_modint<12289>>(seed);
}
