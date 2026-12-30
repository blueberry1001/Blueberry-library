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
#include <utility>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/combinations.hpp"

using namespace std;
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


template<class Mint>
int run(int lo, int hi, int count, int queries, const string& shape) {
  using Table = blueberry::Combinations<Mint>;
  mt19937_64 rng(20261212);
  vector<int> limits(count);
  for (int& n : limits) n = lo + rng() % (hi - lo + 1);
  vector<pair<int,int>> input(queries);
  for (int i = 0; i < queries; ++i) {
    const int limit = limits[i % count];
    int n = rng() % (limit + 1);
    int k = rng() % (n + 1);
    if (shape == "boundary") k = i & 1 ? n : 0;
    if (shape == "uniform") k = rng() % (limit + 1);
    input[i] = {n,k};
  }
  vector<Table> tables;
  tables.reserve(count);
  uint64_t hash = 0;
  const auto start = Clock::now();
  const auto cpu = clock();
  for (int n : limits) tables.emplace_back(n);
  const auto built = clock();
  const auto middle = Clock::now();
  const bool perm = shape == "permutation";
  for (int i = 0; i < queries; ++i) {
    const auto [n,k] = input[i];
    const auto& t = tables[i % count];
    hash += perm ? t.P(n,k).val() : t.C(n,k).val();
  }
  const auto stop = clock();
  const auto end = Clock::now();
  if (cpu == clock_t(-1) || built == clock_t(-1) || stop == clock_t(-1)) return 3;
  for (const auto& t : tables) for (int i = 0; i <= t.limit(); ++i) {
    hash = hash * 1000003 + t.fact(i).val();
    hash = hash * 1000003 + t.inv_fact(i).val();
  }
  cout << hash << ' ' << (built - cpu) * 1000.0 / CLOCKS_PER_SEC << ' '
       << (stop - built) * 1000.0 / CLOCKS_PER_SEC << ' '
       << chrono::duration<double, milli>(middle - start).count() << ' '
       << chrono::duration<double, milli>(end - middle).count() << '\n';
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2) return measure_driver(argv[1]);
  if (argc != 7) return 1;
  const int lo = stoi(argv[1]), hi = stoi(argv[2]), mod = stoi(argv[3]);
  const int count = stoi(argv[4]), queries = stoi(argv[5]);
  if (lo < 0 || hi < lo || hi >= mod || count < 1 || queries < 0) return 2;
  if (mod == 998244353) return run<atcoder::modint998244353>(lo,hi,count,queries,argv[6]);
  if (mod == 1000000007) return run<atcoder::modint1000000007>(lo,hi,count,queries,argv[6]);
  using D = atcoder::dynamic_modint<0>;
  D::set_mod(mod);
  return run<D>(lo,hi,count,queries,argv[6]);
}
