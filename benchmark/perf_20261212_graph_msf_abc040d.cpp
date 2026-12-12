#include <algorithm>
#include <iostream>
#include <numeric>
#include <tuple>
#include <utility>
#include <vector>
#include <atcoder/dsu>
#include "blueberry/graph/minimum-spanning-forest.hpp"
using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  vector<tuple<int, int, long long>> edges(m);
  for (auto& [u, v, w] : edges) {
    cin >> u >> v >> w;
    --u; --v; w = -w;
  }
  auto ids = blueberry::minimum_spanning_forest(n, edges).second;
  int q;
  cin >> q;
  vector<pair<int, int>> queries(q);
  for (auto& [v, w] : queries) { cin >> v >> w; --v; }
  vector<int> order(q), ans(q);
  iota(order.begin(), order.end(), 0);
  sort(order.begin(), order.end(), [&](int i, int j) { return queries[i].second > queries[j].second; });
  atcoder::dsu d(n);
  size_t pos = 0;
  for (int i : order) {
    auto [v, w] = queries[i];
    while (pos < ids.size() && get<2>(edges[ids[pos]]) < -w) {
      const auto& [a, b, cost] = edges[ids[pos++]];
      d.merge(a, b);
    }
    ans[i] = d.size(v);
  }
  for (int x : ans) cout << x << '\n';
}
