#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>
#include <atcoder/modint>
#include <blueberry/math/multipoint-evaluation.hpp>
#include <blueberry/math/polynomial-interpolation.hpp>

using namespace std;
using Mint = atcoder::modint998244353;
using Vec = vector<Mint>;

int main(int argc, char** argv) {
  if (argc != 6 && argc != 7) return 1;
  const string op = argv[1], shape = argv[4];
  const int n = stoi(argv[2]), m = stoi(argv[3]), calls = stoi(argv[5]);
  const bool eval = op == "eval";
  if (n < 1 || m < 1 || calls < 1 || (!eval && (op != "interp" || n != m))) return 1;
  Vec a(n), x(m);
  if (shape == "max_random_00") {
    if (argc != 7) return 1;
    ifstream in(argv[6]);
    int u, v;
    if (!(in >> u) || u != n || (eval && (!(in >> v) || v != m))) return 2;
    for (auto* series : {eval ? &a : &x, eval ? &x : &a}) {
      for (auto& y : *series) {
        if (!(in >> v)) return 2;
        y = v;
      }
    }
  } else {
    mt19937_64 rng(20261212);
    unordered_set<int> seen;
    for (int i = 0; i < m; ++i) {
      if (eval && shape == "repeat") x[i] = i % 7;
      else if (eval && shape == "same") x[i] = 0;
      else if (shape == "grid") x[i] = i;
      else {
        do x[i] = rng(); while (!seen.insert(x[i].val()).second);
      }
    }
    for (int i = 0; i < n; ++i) {
      if (shape == "zero" || (shape == "sparse" && i % 64 != 0)) continue;
      a[i] = rng();
    }
    if (eval && shape == "sparse") a.back() = 1;
    if (eval && shape == "roots") {
      const int r = min({12, n - 1, m});
      fill(a.end() - r, a.end(), Mint(0));
      a[n - r - 1] = 1;
      for (int i = 0; i < r; ++i) {
        for (int j = n - 1; j > 0; --j) a[j] = a[j - 1] - x[i] * a[j];
        a[0] *= -x[i];
      }
    }
    if (!eval && shape == "quadratic")
      for (int i = 0; i < n; ++i) a[i] = x[i] * x[i] * 3 + 5;
  }
  vector<Vec> results(calls);
  const auto start = chrono::steady_clock::now();
  const auto cpu = clock();
  for (auto& out : results)
    out = eval ? blueberry::multipoint_evaluation(a, x) : blueberry::polynomial_interpolation(x, a);
  const auto end = clock();
  const double wall = chrono::duration<double, milli>(chrono::steady_clock::now() - start).count();
  if (cpu == clock_t(-1) || end == clock_t(-1)) return 3;
  uint64_t hash = 0;
  for (const auto& out : results) {
    if (static_cast<int>(out.size()) != m) return 4;
    for (Mint y : out) hash = hash * 1000003 + y.val();
  }
  const Vec& f = eval ? a : results.front();
  const Vec& y = eval ? results.front() : a;
  if (eval && shape == "roots")
    for (int i = 0; i < min({12, n - 1, m}); ++i) if (y[i] != Mint(0)) return 5;
  for (int i : {0, m / 2, m - 1}) {
    Mint value = 0;
    for (auto it = f.rbegin(); it != f.rend(); ++it) value = value * x[i] + *it;
    if (value != y[i]) return 5;
  }
  cout << (end - cpu) * 1000.0 / CLOCKS_PER_SEC << ' ' << hash << ' ' << wall << '\n';
}
