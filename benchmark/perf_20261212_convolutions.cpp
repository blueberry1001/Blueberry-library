#include <bit>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <type_traits>
#include <vector>
#include <atcoder/modint>
#include <blueberry/math/divisor-convolution.hpp>
#include <blueberry/math/sample-point-shift.hpp>
#include <blueberry/math/subset-convolution.hpp>

using namespace std;
using Mint = atcoder::modint998244353;

template<class T>
void run(const string& op, int n, const string& shape, int calls) {
  mt19937_64 rng(20261212);
  vector<T> a(n), b(n);
  auto coefficient = [&](unsigned i) -> T {
    if constexpr (is_same_v<T, int64_t>) return int(rng() % 17) - 8;
    if (shape == "negative") return -1;
    if (shape == "sparse" && (op == "subset" ? popcount(i) > 2 : rng() % 64 != 0)) return 0;
    return T(rng());
  };
  for (int i = 0; i < n; ++i) {
    a[i] = coefficient(i);
    b[i] = coefficient(i);
  }
  auto measure = [&](auto operation, int size, const vector<T>& initial = {}) {
    vector<vector<T>> results(calls, initial);
    const auto start = chrono::steady_clock::now();
    const auto cpu = clock();
    for (auto& out : results) operation(out);
    const auto end = clock();
    const double wall = chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
    if (cpu == clock_t(-1) || end == clock_t(-1)) abort();
    uint64_t hash = 0;
    for (const auto& out : results) {
      if (static_cast<int>(out.size()) != size) abort();
      for (auto x : out) {
        if constexpr (is_same_v<T, Mint>) hash = hash * 1000003 + x.val();
        else hash = hash * 1000003 + static_cast<uint64_t>(x);
      }
    }
    cout << (end - cpu) * 1000.0 / CLOCKS_PER_SEC << ' ' << hash << ' ' << wall << '\n';
  };
  if (op == "subset") measure([&](auto& out) { out = blueberry::subset_convolution(a, shape == "same" ? a : b); }, n);
  else if (op == "gcd") measure([&](auto& out) { out = blueberry::gcd_convolution(a, b); }, n);
  else if (op == "lcm") measure([&](auto& out) { out = blueberry::lcm_convolution(a, b); }, n);
  else if (op == "divisor_zeta") measure(blueberry::divisor_zeta<T>, n, a);
  else if (op == "divisor_mobius") measure(blueberry::divisor_mobius<T>, n, a);
  else if (op == "multiple_zeta") measure(blueberry::multiple_zeta<T>, n, a);
  else if (op == "multiple_mobius") measure(blueberry::multiple_mobius<T>, n, a);
  else if (op == "shift") {
    if constexpr (is_same_v<T, Mint>) {
      int start = n, count = n;
      if (shape == "known") start = 0;
      if (shape == "overlap") start = n / 2;
      if (shape == "wrap" || shape == "wrap_long") start = Mint::mod() - 16384;
      if (shape == "wrap_long" || shape == "long") count = 65536;
      if (shape == "short1") count = 1;
      if (shape == "short60") count = 60;
      if (shape == "short61") count = 61;
      measure([&](auto& out) { out = blueberry::sample_point_shift(a, Mint(start), count); }, count);
    } else abort();
  } else abort();
}

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  const string op = argv[1], shape = argv[3];
  const int n = stoi(argv[2]), calls = stoi(argv[4]);
  if (n < 1 || calls < 1 || (op == "subset" && !has_single_bit(unsigned(n)))) return 2;
  if (shape == "i64") run<int64_t>(op, n, shape, calls);
  else run<Mint>(op, n, shape, calls);
}
