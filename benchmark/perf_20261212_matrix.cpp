#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/matrix.hpp"

using namespace std;
using Mint = atcoder::modint998244353;
using Matrix = blueberry::Matrix<Mint>;
using Clock = chrono::steady_clock;

int measure_driver(const char* driver) {
  const auto start = Clock::now();
  const auto pid = fork();
  if (pid == 0) {
    execl(driver, driver, nullptr);
    _exit(127);
  }
  int status;
  rusage usage{};
  if (pid < 0 || wait4(pid, &status, 0, &usage) != pid || status != 0) return 1;
  double wall = chrono::duration<double, milli>(Clock::now() - start).count();
  double cpu = (usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000.0
             + (usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) * 0.001;
  fprintf(stderr, "%.4f %.4f %ld\n", cpu, wall, usage.ru_maxrss);
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2) return measure_driver(argv[1]);
  if (argc != 5) return 1;
  const int lo = stoi(argv[1]), hi = stoi(argv[2]), calls = stoi(argv[4]);
  if (lo < 0 || hi < lo || hi > 4096 || calls < 1) return 2;
  const string shape = argv[3];
  const string mix[] = {"dense", "upper", "weighted_cycle", "sparse", "duplicate", "diagonal"};
  mt19937_64 rng(20261212);
  vector<Matrix> inputs;
  inputs.reserve(calls);
  for (int t = 0; t < calls; ++t) {
    const auto& type = shape == "mixed" ? mix[t % 6] : shape;
    const int n = lo + rng() % (hi - lo + 1);
    auto& a = inputs.emplace_back(n, n);
    for (int i = 0; i < n; ++i) {
      if (type == "diagonal" || type == "weighted_cycle") {
        a(i, type == "diagonal" ? i : (i + 1) % n) = 1 + rng() % (Mint::mod() - 1);
      } else if (type == "identity") {
        a(i,i) = 1;
      } else if (type == "upper" || type == "lower") {
        a(i,i) = 1;
        for (int j = 0; j < n; ++j) if (type == "upper" ? i < j : i > j) a(i,j) = rng();
      } else if (type == "lowrank") {
        const int r = min(n, 8);
        if (i < r) {
          a(i,i) = 1;
          for (int j = r; j < n; ++j) a(i,j) = rng();
        } else {
          for (int k = 0; k < r; ++k) {
            const Mint c = rng();
            for (int j = 0; j < n; ++j) a(i,j) += c * a(k,j);
          }
        }
      } else if (type == "sparse") {
        for (int j = 0; j < n; ++j) if (i == j || rng() % 32 == 0) a(i,j) = rng();
      } else if (type == "dense" || type == "duplicate") {
        for (int j = 0; j < n; ++j) a(i,j) = rng();
      } else if (type != "zero") return 2;
    }
    if (n && type == "duplicate")
      for (int j = 0; j < n; ++j) a(n - 1,j) = n == 1 ? Mint(0) : a(0,j);
  }
  vector<optional<Matrix>> outputs(calls);
  const auto start = Clock::now();
  const auto cpu = clock();
  for (int t = 0; t < calls; ++t) outputs[t] = inputs[t].inv();
  const auto end = clock();
  const double wall = chrono::duration<double, milli>(Clock::now() - start).count();
  if (cpu == clock_t(-1) || end == clock_t(-1)) return 3;
  uint64_t hash = 0;
  for (int t = 0; t < calls; ++t) {
    const int n = inputs[t].rows();
    const auto& inv = outputs[t];
    hash = (hash * 1000003 + n) * 2 + bool(inv);
    if (!inv) continue;
    if (inv->rows() != n || inv->cols() != n) return 4;
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) hash = hash * 1000003 + (*inv)(i,j).val();
  }
  cout << hash << ' ' << (end - cpu) * 1000.0 / CLOCKS_PER_SEC << ' ' << wall << '\n';
}
