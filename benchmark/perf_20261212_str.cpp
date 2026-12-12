#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "blueberry/string/eertree.hpp"
#include "blueberry/string/manacher.hpp"
#include "blueberry/string/prefix-function.hpp"

using namespace std;

int main() {
  mt19937 rng(20261212);
  for (int n : {32, 4096, 500000}) {
    for (string shape : {"lower", "binary", "biased", "unary", "periodic", "fallback", "absent", "whole", "longer"}) {
      const int m = n / 8;
      vector<string> texts(max(1, 500000 / n), string(n, 'a')), patterns;
      for (auto& s : texts) {
        for (int i = 0; i < n; ++i) {
          if (shape == "binary") s[i] += rng() % 2;
          else if (shape == "biased") s[i] += rng() % 20 == 0;
          else if (shape == "periodic") s[i] = "abacaba"[i % 7];
          else if (shape == "fallback") s[i] += i % m == m - 1;
          else if (shape != "unary") s[i] += rng() % 26;
        }
        string p = s.substr(n / 2, m);
        if (shape == "fallback") p = string(m - 1, 'a') + 'c';
        if (shape == "absent") p[0] = '?';
        if (shape == "whole") p = s;
        if (shape == "longer") p = s + s;
        patterns.push_back(p);
      }
      auto measure = [&](const char* op, auto run) {
        chrono::steady_clock::duration elapsed{};
        uint64_t hash = 0;
        for (size_t i = 0; i < texts.size(); ++i) {
          auto start = chrono::steady_clock::now();
          auto result = run(i);
          elapsed += chrono::steady_clock::now() - start;
          hash = hash * 1000003 + result.size();
          for (int x : result) hash = hash * 1000003 + x;
        }
        cout << op << ',' << n << ',' << shape << ',' << texts.size() << ',' << hash << ','
             << chrono::duration<double, milli>(elapsed).count() << '\n';
      };
      if (shape != "absent" && shape != "whole" && shape != "longer") {
        measure("manacher", [&](size_t i) { return blueberry::manacher(texts[i]); });
        measure("prefix", [&](size_t i) { return blueberry::prefix_function(texts[i]); });
        const blueberry::Eertree<> tree(texts.front());
        uint64_t hash = 0;
        for (auto x : tree.count()) hash = hash * 1000003 + x;
        const int d = tree.size(), calls = max(1, 1500000 / d);
        const auto start = chrono::steady_clock::now();
        for (int j = 0; j < calls; ++j) {
          const auto counts = tree.count();
          hash += counts[1 + j % d];
        }
        const auto elapsed = chrono::steady_clock::now() - start;
        cout << "eertree," << n << ',' << shape << '-' << d << ',' << calls << ',' << hash << ','
             << chrono::duration<double, milli>(elapsed).count() << '\n';
      }
      measure("kmp", [&](size_t i) { return blueberry::kmp_search(texts[i], patterns[i]); });
    }
  }
}
