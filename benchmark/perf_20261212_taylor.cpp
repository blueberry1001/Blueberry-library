#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/stirling-second.hpp"
#include "blueberry/math/taylor-shift.hpp"

using namespace std;
using Mint = atcoder::modint998244353;
using Poly = vector<Mint>;

int main(int argc, char** argv) {
  using Clock = chrono::steady_clock;
  if (argc == 2) {
    const auto start = Clock::now();
    const auto pid = fork();
    if (pid == 0) {
      execl(argv[1], argv[1], nullptr);
      _exit(127);
    }
    int status;
    rusage usage{};
    if (pid < 0 || wait4(pid, &status, 0, &usage) != pid || status != 0) return 1;
    const double wall = chrono::duration<double, milli>(Clock::now() - start).count();
    const double cpu = (usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000.0
                     + (usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) * 0.001;
    fprintf(stderr, "%.4f %.4f %ld\n", cpu, wall, usage.ru_maxrss);
    return 0;
  }
  if (argc != 5) return 1;
  const bool shift = string(argv[1]) == "taylor-shift";
  const string shape = argv[3];
  const int n = stoi(argv[2]), calls = stoi(argv[4]);
  if (n < 0 || calls <= 0 || (!shift && string(argv[1]) != "stirling-second")) return 1;
  mt19937_64 rng(20261212);
  Poly f(shift ? n : 0);
  for (auto& x : f) x = rng();
  Mint c = rng();
  if (shape == "zero_c") c = 0;
  if (shape == "trailing") fill(f.begin() + n / 2, f.end(), Mint(0));
  if (shape == "zero") fill(f.begin(), f.end(), Mint(0));
  if (shape == "max") fill(f.begin(), f.end(), Mint(-1));
  if (shape == "sparse")
    for (int i = 0; i + 1 < n; ++i) if (i % 64) f[i] = 0;
  vector<Poly> results(calls);
  const auto start = Clock::now();
  const auto cpu = clock();
  for (auto& out : results)
    out = shift ? blueberry::taylor_shift(f, c) : blueberry::stirling_second<Mint>(n);
  const auto end = clock();
  const double wall = chrono::duration<double, milli>(Clock::now() - start).count();
  if (cpu == clock_t(-1) || end == clock_t(-1)) return 2;
  rusage usage{};
  if (getrusage(RUSAGE_SELF, &usage) != 0) return 3;
  uint64_t hash = 0;
  for (const auto& out : results) {
    if (static_cast<int>(out.size()) != n + !shift) return 4;
    for (auto x : out) hash = hash * 1000003 + x.val();
  }
  const auto& g = results.front();
  for (Mint x : {Mint(0), Mint(-1), Mint(123456789)}) {
    Mint lhs = 0, rhs = 0;
    if (shift) {
      for (int i = n - 1; i >= 0; --i) {
        lhs = lhs * x + g[i];
        rhs = rhs * (x + c) + f[i];
      }
    } else {
      for (int i = n; i >= 0; --i) lhs = lhs * (x - i) + g[i];
      rhs = x.pow(n);
    }
    if (lhs != rhs) return 5;
  }
  cout << hash << ' ' << (end - cpu) * 1000.0 / CLOCKS_PER_SEC << ' ' << wall
       << ' ' << usage.ru_maxrss << '\n';
}
