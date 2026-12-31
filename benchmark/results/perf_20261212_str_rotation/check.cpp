#include <algorithm>
#include <cassert>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "blueberry/string/lyndon-factorization.hpp"
#include "blueberry/string/lyndon-factorization.hpp"

using namespace std;

template <class Seq, class Compare>
void check(const Seq& s, Compare comp) {
  int n = s.size(), best = 0;
  for (int i = 1; i < n; ++i) {
    for (int k = 0; k < n; ++k) {
      auto x = s[(i + k) % n], y = s[(best + k) % n];
      if (comp(y, x)) break;
      if (comp(x, y)) { best = i; break; }
    }
  }
  assert(blueberry::minimum_rotation(s, comp) == best);
}

int by_lyndon(const string& s) {
  if (s.empty()) return 0;
  auto b = blueberry::lyndon_factorization(s + s);
  auto it = lower_bound(b.begin(), b.end(), int(s.size()));
  return it[-1] % (*it - it[-1]);
}

string normalize(string s) {
  rotate(s.begin(), s.begin() + blueberry::minimum_rotation(s), s.end());
  return s;
}

int main(int argc, char** argv) {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  string_view mode = argc == 2 ? argv[1] : "";
  if (mode == "--clock") {
    int n;
    cin >> n;
    auto read = [&] {
      string s(360000, 0);
      for (int i = 0, x; i < n; ++i) { cin >> x; s[x] = 1; }
      return normalize(std::move(s));
    };
    auto first = read();
    cout << (first == read() ? "possible" : "impossible") << '\n';
    return 0;
  }
  if (mode == "--index") {
    int t;
    cin >> t;
    for (string s; t-- && cin >> s;) cout << blueberry::minimum_rotation(s) + 1 << '\n';
    return 0;
  }
  if (mode == "--rotation" || mode == "--lc") {
    string s;
    if (!(cin >> s)) return 1;
    if (mode == "--rotation") {
      cout << normalize(s) << '\n';
      return 0;
    }
    assert(blueberry::minimum_rotation(s) == by_lyndon(s));
    auto b = blueberry::lyndon_factorization(s);
    for (int i = 1; i < int(b.size()); ++i)
      assert(blueberry::minimum_rotation(string_view(s).substr(b[i - 1], b[i] - b[i - 1])) == 0);
    for (int i = 0; i < int(b.size()); ++i) cout << (i ? " " : "") << b[i];
    cout << '\n';
    return 0;
  }
  for (string s : {"", "abab", "baba", "alfa", "aaba", "0010", "banana"}) {
    check(s, less<>{});
    check(s, greater<>{});
  }
  for (int id = 1; id < (1 << 17); ++id) {
    string s;
    for (int x = id; x > 1; x /= 2) s += (x & 1) ? char(255) : char(0);
    check(s, less<>{});
    check(s, greater<>{});
    assert(blueberry::minimum_rotation(s) == by_lyndon(s));
  }
  mt19937 rng(20261212);
  for (int trial = 0; trial < 10000; ++trial) {
    vector<int> a(rng() % 256);
    for (auto& x : a) x = int(rng());
    check(a, less<>{});
    check(a, [](int x, int y) { return (x & 3) < (y & 3); });
  }
  for (int n : {999999, 1000000}) {
    string s(n, 'a');
    assert(blueberry::minimum_rotation(s) == 0);
    s[0] = 'b';
    assert(blueberry::minimum_rotation(s) == 1);
    assert(blueberry::minimum_rotation(s, greater<>{}) == 0);
  }
}
