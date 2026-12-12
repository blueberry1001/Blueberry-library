#include <algorithm>
#include <iostream>
#include <vector>
using namespace std;
using ll = long long;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, q;
  if (!(cin >> n >> q)) return 1;
  vector<ll> a(n);
  for (ll& x : a) cin >> x;
  vector<vector<int>> g(n);
  for (int i = 1, v, u; i < n; ++i) {
    cin >> u >> v;
    --u; --v;
    g[u].push_back(v);
    g[v].push_back(u);
  }
  vector<int> pos(n, -1), order(n), parent(n);
  pos[0] = 0;
  for (int i = 0, k = 1; i < n; ++i) {
    for (int v : g[order[i]]) if (pos[v] == -1) {
      pos[v] = k;
      order[k] = v;
      parent[k++] = i;
    }
  }
  vector<ll> w(n), skip(n), take(n);
  for (int i = 0; i < n; ++i) w[i] = a[order[i]];
  while (q--) {
    int v;
    ll x;
    cin >> v >> x;
    w[pos[v - 1]] = x;
    fill(skip.begin(), skip.end(), 0);
    take = w;
    for (int i = n - 1; i > 0; --i) {
      skip[parent[i]] += max(skip[i], take[i]);
      take[parent[i]] += skip[i];
    }
    cout << max(skip[0], take[0]) << '\n';
  }
}
