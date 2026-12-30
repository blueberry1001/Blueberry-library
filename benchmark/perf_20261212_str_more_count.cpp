#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>
#include <atcoder/modint>
#include "blueberry/string/count-subsequences.hpp"

using namespace std;

int main() {
  mt19937 rng(20261212);
  for (int n : {256, 4096, 500000}) {
    for (string shape : {"dense", "permutation", "sorted", "offset", "limits", "two", "biased",
                         "outside", "outlier", "rare", "twice", "larger", "sparse", "wide", "narrow", "unary"}) {
      vector<vector<int>> inputs(max(1, 32768 / n), vector<int>(n));
      for (auto& a : inputs) {
        for (int i = 0; i < n; ++i) {
          int x = rng() % n;
          if (shape == "dense") a[i] = x;
          if (shape == "permutation" || shape == "sorted") a[i] = i;
          if (shape == "offset") a[i] = x - n / 2;
          if (shape == "limits") a[i] = numeric_limits<int>::min() + x;
          if (shape == "two") a[i] = i % 2 ? n - 1 : 0;
          if (shape == "biased") a[i] = x % 20 ? 1 : x;
          if (shape == "outside") a[i] = i == 0 ? 0 : i == n - 1 ? n : x;
          if (shape == "outlier") a[i] = i == n - 2 ? numeric_limits<int>::max() : x;
          if (shape == "rare") a[i] = i == n - 2 ? n : i % 2 ? n - 1 : 0;
          if (shape == "twice") a[i] = i == 0 ? 0 : i == n - 1 ? 2 * n - 1 : static_cast<int>(rng() % (2 * n));
          if (shape == "larger") a[i] = i == 0 ? 0 : i == n - 1 ? 2 * n : static_cast<int>(rng() % (2 * n));
          if (shape == "sparse") a[i] = i == n - 2 ? 2 * n : i % 2 ? 2 * n - 1 : 0;
          if (shape == "wide") a[i] = static_cast<int>(rng());
          if (shape == "narrow") a[i] = x % 32;
        }
        if (shape == "permutation") shuffle(a.begin(), a.end(), rng);
      }
      uint64_t hash = 0;
      auto start = chrono::steady_clock::now();
      for (const auto& a : inputs)
        hash = hash * 1000003 + blueberry::count_subsequences<atcoder::modint998244353>(a).val();
      auto elapsed = chrono::steady_clock::now() - start;
      cout << "count," << n << ',' << shape << ',' << inputs.size() << ',' << hash << ','
           << chrono::duration<double, milli>(elapsed).count() << '\n';
    }
  }
}
