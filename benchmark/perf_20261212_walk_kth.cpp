#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "blueberry/math/linear-recurrence.hpp"

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  const int degree = std::stoi(argv[1]), calls = std::stoi(argv[4]);
  const std::uint64_t k = std::stoull(argv[2]);
  if (degree < 1 || calls < 1) return 2;
  const std::string shape = argv[3];
  using M = atcoder::modint998244353;
  std::mt19937_64 rng(20261212);
  std::vector<M> a(degree), c(degree);
  for (auto& x : a) x = rng();
  if (shape == "sparse") c.back() = 1;
  else if (shape == "random") for (auto& x : c) x = rng();
  else if (shape != "zero") return 3;
  std::uint64_t hash = 0;
  auto start = std::chrono::steady_clock::now();
  const auto before = std::clock();
  for (int i = 0; i < calls; ++i)
    hash = hash * 1000003 + blueberry::linear_recurrence_kth(a,c,k).val();
  const auto after = std::clock();
  const double wall = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  std::cout << hash << ' ' << (after-before)*1000.0/CLOCKS_PER_SEC << ' ' << wall << '\n';
}
