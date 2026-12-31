#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>
#include <atcoder/modint>
#include <blueberry/math/polynomial-product.hpp>

using namespace std;
using Mint = atcoder::modint998244353;
using Factors = vector<vector<Mint>>;

int main() {
  mt19937_64 rng(20261212);
  auto run = [&](string name, int calls, int n, auto degree) {
    Factors f(n);
    size_t length = 1;
    for (int i = 0; i < n; ++i) {
      f[i].resize(degree(i) + 1);
      for (auto& x : f[i]) x = rng();
      if (name == "trailing_zero") f[i].back() = 0;
      if (name == "zero_constant" && f[i].size() == 1) f[i][0] = 0;
      length += f[i].size() - 1;
    }
    vector<Factors> inputs(calls);
    for (int i = 1; i < calls; ++i) inputs[i] = f;
    inputs[0] = std::move(f);
    vector<vector<Mint>> outputs(calls);
    const auto start = chrono::steady_clock::now();
    const auto cpu = clock();
    for (int i = 0; i < calls; ++i) outputs[i] = blueberry::polynomial_product(std::move(inputs[i]));
    const auto end = clock();
    const double wall = chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
    if (cpu == clock_t(-1) || end == clock_t(-1)) abort();
    uint64_t hash = 0;
    for (const auto& out : outputs) {
      if (out.size() != length) abort();
      for (auto x : out) hash = hash * 1000003 + x.val();
    }
    cout << name << ' ' << n << ' ' << length - 1 << ' ' << calls << ' ' << hash << ' '
         << (end - cpu) * 1000.0 / CLOCKS_PER_SEC << ' ' << wall << '\n';
  };
  for (int n : {2, 64, 128, 256, 8192, 65536, 500000})
    run("linear", n < 8192 ? 65536 / n : 1, n, [](int) { return 1; });
  for (int d : {59, 60, 63, 64, 65})
    run("pair_" + to_string(d), 512, 2, [d](int i) { return i ? (d <= 60 ? 128 - d : 64) : d; });
  for (int d : {2, 3, 15, 16, 64, 65})
    run("uniform", 2, 8192 / d, [d](int) { return d; });
  run("trailing_zero", 1, 8192, [](int) { return 1; });
  run("constants", 4, 8192, [](int i) { return i % 2; });
  run("zero_constant", 8, 8192, [](int i) { return i ? 0 : 65536; });
  run("alternating", 1, 4096, [](int i) { return i % 2 ? 15 : 1; });
  run("skewed", 1, 1024, [](int i) { return i ? 1 : 65535; });
  run("random", 1, 8192, [&](int) { return int(rng() % 20); });
}
