#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include "blueberry/string/longest-common-substring.hpp"

using namespace std;

int main() {
  mt19937 rng(20261212);
  for (int n : {32, 4096, 150000, 500000}) {
    for (string shape : {"lower", "binary", "byte", "biased", "periodic", "disjoint", "almost", "suffix"}) {
      if (n == 500000 && shape != "lower" && shape != "byte") continue;
      chrono::steady_clock::duration elapsed{};
      uint64_t hash = 0;
      int runs = max(1, 32768 / n);
      for (int k = 0; k < runs; ++k) {
        string s(n, 0), t(n, 0);
        int sigma = shape == "binary" ? 2 : shape == "byte" ? 256 : 26;
        for (int i = 0; i < n; ++i) {
          s[i] = static_cast<char>(rng() % sigma);
          t[i] = static_cast<char>(rng() % sigma);
          if (shape == "biased") { s[i] = rng() % 20 == 0; t[i] = rng() % 20 == 0; }
          if (shape == "periodic") { s[i] = i % 7; t[i] = (i + 3) % 7; }
          if (shape == "disjoint") t[i] += 26;
        }
        if (shape == "almost") { t = s; t.back() ^= 1; }
        if (shape == "suffix") t = s.substr(n / 2);
        auto start = chrono::steady_clock::now();
        auto result = blueberry::longest_common_substring(s, t);
        elapsed += chrono::steady_clock::now() - start;
        for (int x : result) hash = hash * 1000003 + x;
      }
      cout << "lcs," << n << ',' << shape << ',' << runs << ',' << hash << ','
           << chrono::duration<double, milli>(elapsed).count() << '\n';
    }
  }
}
