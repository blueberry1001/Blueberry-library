#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "blueberry/string/z-algorithm.hpp"

using namespace std;
int main() {
  mt19937 rng(20261212);
  for (int n : {32, 4096, 500000}) {
    for (string shape : {"lower", "binary", "biased", "unary", "periodic", "fallback", "absent", "aba", "alternate", "dna", "bytes"}) {
      vector<string> texts(max(1, 500000 / n), string(n, 'a'));
      for (auto& s : texts) for (int i = 0; i < n; ++i) {
        if (shape == "lower") s[i] += rng() % 26;
        if (shape == "binary") s[i] += rng() % 2;
        if (shape == "biased") s[i] += rng() % 20 == 0;
        if (shape == "periodic") s[i] = "abacaba"[i % 7];
        if (shape == "fallback") s[i] += i % (n / 8) == n / 8 - 1;
        if (shape == "absent") s[i] += i != 0;
        if (shape == "aba") s[i] += i % 3 == 1;
        if (shape == "alternate") s[i] += i % 2;
        if (shape == "dna") s[i] += rng() % 4;
        if (shape == "bytes") s[i] = static_cast<char>(rng() % 256);
      }
      chrono::steady_clock::duration elapsed{};
      uint64_t hash = 0;
      for (const auto& s : texts) {
        auto start = chrono::steady_clock::now();
        auto result = blueberry::z_algorithm(s);
        elapsed += chrono::steady_clock::now() - start;
        for (int x : result) hash = hash * 1000003 + x;
      }
      cout << "z," << n << ',' << shape << ',' << texts.size() << ',' << hash << ','
           << chrono::duration<double, milli>(elapsed).count() << '\n';
    }
  }
}
