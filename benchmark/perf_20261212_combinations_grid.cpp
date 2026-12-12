#include <chrono>
#include <cstdint>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/combinations.hpp"

using M = atcoder::modint1000000007;

M paths(int h, int w, int a, int b) {
  blueberry::Combinations<M> c(h + w - 2);
  M answer = 0;
  for (int r = 1; r <= h - a; ++r)
    answer += c.C(r + b - 2, r - 1) * c.C(h - r + w - b - 1, h - r);
  return answer;
}

M brute(int h, int w, int a, int b) {
  std::vector<M> dp(w + 1);
  dp[1] = 1;
  for (int r = 1; r <= h; ++r) for (int j = 1; j <= w; ++j) {
    if (r > h - a && j <= b) dp[j] = 0;
    else dp[j] += dp[j - 1];
  }
  return dp[w];
}

int main(int argc, char** argv) {
  if (argc == 1) {
    for (int h = 2; h <= 15; ++h) for (int w = 2; w <= 15; ++w)
      for (int a = 1; a < h; ++a) for (int b = 1; b < w; ++b)
        if (paths(h,w,a,b) != brute(h,w,a,b)) return 1;
    return 0;
  }
  if (argc != 7) return 2;
  const int h = std::stoi(argv[1]), w = std::stoi(argv[2]);
  const int a = std::stoi(argv[3]), b = std::stoi(argv[4]);
  const int calls = std::stoi(argv[5]), expected = std::stoi(argv[6]);
  if (a < 1 || b < 1 || h > 100000 || w > 100000 || h <= a || w <= b || calls < 1) return 3;
  std::uint64_t hash = 0;
  const auto start = std::chrono::steady_clock::now();
  const auto cpu = std::clock();
  for (int i = 0; i < calls; ++i) {
    const int answer = paths(h,w,a,b).val();
    if (answer != expected) return 4;
    hash = hash * 1000003 + answer;
  }
  const auto stop = std::clock();
  const auto end = std::chrono::steady_clock::now();
  if (cpu == std::clock_t(-1) || stop == std::clock_t(-1)) return 5;
  std::cout << hash << ' ' << (stop - cpu) * 1000.0 / CLOCKS_PER_SEC << ' '
            << std::chrono::duration<double, std::milli>(end-start).count() << '\n';
}
