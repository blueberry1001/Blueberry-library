#define PROBLEM "https://judge.yosupo.jp/problem/min_cost_b_flow"
#include <iostream>
#include <string>
#include "blueberry/graph/min-cost-flow.hpp"

using namespace std;

static void print_i128(__int128_t x) {
  if (x == 0) {
    cout << '0';
    return;
  }
  if (x < 0) {
    cout << '-';
    unsigned __int128 u = static_cast<unsigned __int128>(-x);
    string s;
    while (u) { s.push_back(char('0' + u % 10)); u /= 10; }
    for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) cout << s[i];
    return;
  }
  unsigned __int128 u = static_cast<unsigned __int128>(x);
  string s;
  while (u) { s.push_back(char('0' + u % 10)); u /= 10; }
  for (int i = static_cast<int>(s.size()) - 1; i >= 0; --i) cout << s[i];
}

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  blueberry::MinCostFlow<long long, long long, __int128_t> mcf(n);
  for (int i = 0; i < n; ++i) {
    long long b;
    cin >> b;
    if (b) mcf.add_supply(i, b);
  }
  for (int i = 0; i < m; ++i) {
    int s, t;
    long long l, u, c;
    cin >> s >> t >> l >> u >> c;
    mcf.add_edge(s, t, l, u, c);
  }
  auto res = mcf.b_flow();
  if (!res) {
    cout << "infeasible\n";
    return 0;
  }
  print_i128(*res);
  cout << '\n';
  for (int i = 0; i < n; ++i) {
    print_i128(mcf.potential(i));
    cout << '\n';
  }
  for (int i = 0; i < m; ++i) cout << mcf.get_edge(i).flow << '\n';
}
