#include <algorithm>
#include <cassert>
#include <climits>
#include <cstddef>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <vector>
#include "blueberry/string/z-algorithm.hpp"
#include "blueberry/string/z-algorithm.hpp"

using namespace std;

struct Pattern {
  int size() const { return INT_MAX; }
  int operator[](size_t i) const { assert(i < 123); return i % 3; }
  int operator[](const char*) const = delete;
};

void check(const string& text, const string& pattern) {
  const int n = text.size(), m = pattern.size();
  const auto len = blueberry::z_match(string_view(text), pattern);
  assert(int(len.size()) == n);
  vector<int> dp(n + 1, n + 1);
  dp[0] = 0;
  for (int i = 0; i < n; ++i) {
    int j = 0;
    while (j < m && i + j < n && text[i + j] == pattern[j]) {
      ++j;
      dp[i + j] = min(dp[i + j], dp[i] + 1);
    }
    assert(len[i] == j);
  }
  int steps = 0, i = 0, end = 0;
  while (end < n) {
    int prev = end;
    for (; i <= prev; ++i) end = max(end, i + len[i]);
    if (end == prev) { steps = -1; break; }
    ++steps;
  }
  assert(steps == (dp[n] > n ? -1 : dp[n]));
}

int main(int argc, char** argv) {
  if (argc == 2 && string_view(argv[1]) == "--lc") {
    ios::sync_with_stdio(false);
    string s;
    if (!(cin >> s)) return 1;
    cout << s.size();
    for (int x : blueberry::z_match(string_view(s).substr(1), s)) cout << ' ' << x;
    cout << '\n';
    return 0;
  }
  vector<string> words{""};
  for (int i = 0; i < 255; ++i)
    for (char c : {'\0', char(255)}) words.push_back(words[i] + c);
  for (const auto& s : words) for (const auto& t : words) check(s, t);
  mt19937 rng(20261212);
  for (int t = 0; t < 5000; ++t) {
    string text(rng() % 513, 0), pattern(rng() % 513, 0);
    for (auto& c : text) c = char(rng() % (2 << (t % 8)));
    for (auto& c : pattern) c = char(rng() % (2 << (t % 8)));
    check(text, pattern);
  }
  check(string(4096, 'a') + 'b' + string(1024, 'a'), string(64, 'a'));
  vector<short> text(123);
  for (int i = 0; i < 123; ++i) text[i] = i % 3;
  assert(blueberry::z_match(text, Pattern{}) == blueberry::z_algorithm(text));
  assert(blueberry::z_match(vector<bool>{true}, vector<int>{1}) == vector<int>{1});
  const vector<bool> bits{true, false, true};
  assert(blueberry::z_match(vector<int>{1, 0, 1, 0, 1}, bits) == vector<int>({3, 0, 3, 0, 1}));
  for (int n : {2, 5, 11, 23, 47, 95, 191, 383, 767, 1535}) {
    string s, p(n, 'a');
    for (int k = 2; k < n; k = 2 * k + 1) s += p.substr(0, k) + 'b';
    check(s + p, p);
    check(p, s + p);
  }
}
