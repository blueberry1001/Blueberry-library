#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <blueberry/math/formal-power-series.hpp>
#include <blueberry/math/linear-recurrence.hpp>

using namespace std;
using Mint = atcoder::modint998244353;
using FPS = blueberry::FPS<Mint>;

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  const string op = argv[1], shape = argv[3];
  const int n = stoi(argv[2]), repeat = stoi(argv[4]);
  mt19937_64 rng(20261212);
  const int source = shape == "short" ? 7 : shape == "long" ? 8 * n : n;
  FPS f(source), g(n);
  for (auto& v : f) v = shape == "zero" ? Mint(0) : shape == "negative" ? Mint(-1) : Mint(rng());
  for (auto& v : g) v = rng();
  if (shape == "shift") fill_n(f.begin(), n / 2, Mint(0));
  if (shape == "sparse") {
    fill(g.begin(), g.end(), Mint(0));
    g.back() = 1;
  }
  if (op != "kth") {
    Mint first = op == "exp" ? 0 : op == "sqrt" || op == "sqrt_with" ? 4 : 1;
    f[shape == "shift" ? n / 2 : 0] = shape == "reject" ? Mint(3) : first;
  }
  const uint64_t k = shape == "near" ? n + 1 : shape == "max" ? UINT64_MAX : 1000000000000000000ULL;
  auto run = [&]() -> FPS {
    if (op == "inv") return f.inv(n);
    if (op == "log") return f.log(n);
    if (op == "exp") return f.exp(n);
    if (op == "sqrt") return f.sqrt(n);
    if (op == "sqrt_with") return f.sqrt_with([](Mint) { return Mint(-2); }, n);
    if (op == "pow") return f.pow(123456789, n);
    if (op == "kth") return {blueberry::linear_recurrence_kth<Mint>(f, g, k)};
    abort();
  };
  const unsigned expected = op == "kth" ? 1 : shape == "reject" ? 0 : n;
  uint64_t checksum = 0;
  const auto start = chrono::steady_clock::now();
  for (int i = 0; i < repeat; ++i) {
    const auto ans = run();
    if (ans.size() != expected) return 2;
    for (Mint x : ans) checksum = checksum * 1000003 + x.val();
  }
  const double ms = chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
  cout << ms << ' ' << checksum << '\n';
}
