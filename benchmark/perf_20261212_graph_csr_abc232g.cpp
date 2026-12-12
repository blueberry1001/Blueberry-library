#include <algorithm>
#include <cstddef>
#include <iostream>
#include <tuple>
#include <utility>
#include <vector>
#include "blueberry/graph/dijkstra.hpp"
using namespace std;
using Rows = vector<pair<int, int>>;
using Edges = vector<tuple<int, int, int>>;

Rows sorted_b(const vector<int>& b) {
  Rows p(b.size());
  for (int i = 0; i < int(b.size()); ++i) p[i] = {b[i], i};
  sort(p.begin(), p.end());
  return p;
}

void emit(const vector<int>& a, const Rows& p, int m, auto add) {
  int n = int(a.size());
  for (int i = 0; i < n; ++i) {
    int j = lower_bound(p.begin(), p.end(), pair{m - a[i], 0}) - p.begin();
    if (j == n) j = 0;
    add(i, n + j, (a[i] + p[j].first) % m);
  }
  for (int i = 0; i < n; ++i) {
    int j = (i + 1 == n ? 0 : i + 1);
    add(n + i, p[i].second, 0);
    add(n + i, n + j, p[j].first - p[i].first + (j == 0 ? m : 0));
  }
}

Edges compress(const vector<int>& a, const Rows& p, int m) {
  Edges edges;
  edges.reserve(3 * a.size());
  emit(a, p, m, [&](int u, int v, int w) { edges.emplace_back(u, v, w); });
  return edges;
}
#if !defined(ABC232_G_CHECK) && !defined(ABC232_G_BENCH)

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n, m;
  cin >> n >> m;
  vector<int> a(n), b(n);
  for (auto& x : a) cin >> x;
  for (auto& x : b) cin >> x;
  auto p = sorted_b(b);
  auto edges = compress(a, p, m);
  blueberry::WeightedCsrGraph<int> graph(2 * n, edges);
  cout << blueberry::dijkstra_path(graph, 0, n - 1).first << '\n';
}
#else
#include <random>

using List = blueberry::WeightedGraph<int>;

List make_list(int n) {
  List g(2 * n);
  for (int i = n; i < 2 * n; ++i) g[i].reserve(2);
  return g;
}

List buffered(int n, const Edges& edges) {
  auto g = make_list(n);
  for (auto [u, v, w] : edges) g[u].push_back({v, w});
  return g;
}

List direct(const vector<int>& a, const Rows& p, int m) {
  auto g = make_list(int(a.size()));
  emit(a, p, m, [&](int u, int v, int w) { g[u].push_back({v, w}); });
  return g;
}

#ifdef ABC232_G_CHECK
#ifdef NDEBUG
#error ABC232_G_CHECK requires assertions
#endif
#include <cassert>

int tested, sources;

void test(const vector<int>& a, const vector<int>& b, int m) {
  int n = int(a.size());
  ++tested;
  vector<vector<long long>> mat(n, vector<long long>(n));
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      if (i != j) mat[i][j] = (0LL + a[i] + b[j]) % m;
  auto p = sorted_b(b);
  auto edges = compress(a, p, m);
  assert(int(edges.size()) == 3 * n);
  blueberry::WeightedCsrGraph<int> g(2 * n, edges);
  auto list = buffered(n, edges), stream = direct(a, p, m);
  for (int i = 0; i < 2 * n; ++i) {
    assert(g[i].size() == list[i].size() && g[i].size() == stream[i].size());
    for (int j = 0; j < int(g[i].size()); ++j) {
      auto w = g[i][j], x = list[i][j], y = stream[i][j];
      assert(w.to == x.to && w.cost == x.cost && w.to == y.to && w.cost == y.cost);
      assert(0 <= w.cost && w.cost <= m);
    }
  }
  for (int s = 0; s < (n <= 4 ? n : 1); ++s) {
    ++sources;
    vector<long long> dist(n, 1LL << 62);
    vector<bool> used(n);
    dist[s] = 0;
    for (int it = 0; it < n; ++it) {
      int v = -1;
      for (int i = 0; i < n; ++i)
        if (!used[i] && (v == -1 || dist[v] > dist[i])) v = i;
      used[v] = true;
      for (int i = 0; i < n; ++i)
        if (i != v) dist[i] = min(dist[i], dist[v] + mat[v][i]);
    }
    auto all = blueberry::dijkstra(g, s);
    for (int i = 0; i < n; ++i) assert(all.distance[i] == dist[i]);
    int t = (s + n - 1) % n;
    auto path = blueberry::dijkstra_path(g, s, t);
    assert(path == blueberry::dijkstra_path(list, s, t));
    assert(path == blueberry::dijkstra_path(stream, s, t));
    assert(path.first == dist[t] && path.second == all.path_to(t));
    assert(!path.second.empty() && path.second.front() == s && path.second.back() == t);
    int last = s;
    long long sum = 0;
    for (size_t k = 1; k < path.second.size(); ++k) {
      int u = path.second[k];
      if (u >= n) continue;
      assert(last != u);
      sum += mat[last][u];
      last = u;
    }
    assert(sum == dist[t]);
  }
}

int main() {
  for (int n = 2; n <= 4; ++n) for (int m = 2; m <= (n == 4 ? 3 : 4); ++m) {
    int lim = 1;
    for (int i = 0; i < 2 * n; ++i) lim *= m;
    for (int mask = 0; mask < lim; ++mask) {
      vector<int> a(n), b(n);
      int x = mask;
      for (int i = 0; i < n; ++i) {
        a[i] = x % m;
        x /= m;
        b[i] = x % m;
        x /= m;
      }
      test(a, b, m);
    }
  }
  cout << "exhaustive " << tested << " inputs, " << sources << " sources\n";
  mt19937 rng(20261212);
  for (int it = 0; it < 2000; ++it) {
    int n = 2 + rng() % 39;
    if (it < 20) n = 127 + it;
    if (it >= 20 && it < 30) n = 250 + it - 20;
    int m = it % 3 == 0 ? 1000000000 : it % 3 == 1 ? 2 + rng() % 8 : 2 + rng() % 999999999;
    vector<int> a(n), b(n);
    for (int i = 0; i < n; ++i) {
      a[i] = rng() % m;
      b[i] = rng() % m;
      if (it % 7 == 0) a[i] = 0;
      if (it % 7 == 1) b[i] = m - 1;
      if (it % 7 == 2) b[i] = (m - a[i]) % m;
      if (it % 7 == 3) a[i] = b[i] = 0;
      if (it % 7 == 4) a[i] = m - 1;
    }
    test(a, b, m);
  }
  cout << "total " << tested << " inputs, " << sources << " sources\n";
}
#else
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <string>

int64_t cpu() {
  timespec t;
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
  return t.tv_sec * 1000000000LL + t.tv_nsec;
}

int main(int argc, char** argv) {
  if (argc != 3) return 2;
  string name = argv[1], mode = argv[2];
  if (name != "random" && name != "small" && name != "ties" && name != "ordered") return 2;
  int n = name == "small" ? 1024 : 200000;
  int m = name == "ties" ? 17 : 1000000000;
  vector<int> a(n), b(n);
  mt19937 rng(20261212);
  for (int& x : a) x = rng() % m;
  for (int& x : b) x = rng() % m;
  if (name == "ordered") {
    fill(a.begin(), a.end(), 0);
    for (int i = 0; i < n; ++i) b[i] = i * (m / n);
  }
  pair<int, vector<int>> result;
  int64_t sorted = 0, generated = 0, built = 0, queried = 0;
  auto run = [&](const auto& g) {
    built = cpu();
    result = blueberry::dijkstra_path(g, 0, n - 1);
    queried = cpu();
  };
  using Clock = chrono::steady_clock;
  auto before = Clock::now();
  auto start = cpu();
  {
    auto p = sorted_b(b);
    sorted = cpu();
    if (mode == "direct") run(direct(a, p, m));
    else {
      auto edges = compress(a, p, m);
      generated = cpu();
      if (mode == "csr") run(blueberry::WeightedCsrGraph<int>(2 * n, edges));
      else if (mode == "list") run(buffered(n, edges));
      else return 2;
    }
  }
  auto done = cpu();
  auto wall = chrono::duration_cast<chrono::nanoseconds>(Clock::now() - before).count();
  uint64_t hash = 0;
  for (int v : result.second) hash = hash * 1000003 + v;
  FILE* f = fopen("/proc/self/status", "r");
  if (!f) return 3;
  char buf[256];
  int hwm = 0;
  while (fgets(buf, sizeof(buf), f)) if (sscanf(buf, "VmHWM: %d", &hwm) == 1) break;
  fclose(f);
  if (!hwm) return 3;
  cout << n << ',' << m << ',' << result.first << ',' << result.second.size() << ',' << hash << ','
       << sorted - start << ',';
  if (generated) cout << generated - sorted;
  cout << ',';
  if (generated) cout << built - generated;
  cout << ',' << built - sorted << ',' << built - start << ',' << queried - built << ','
       << queried - start << ',' << done - queried << ',' << done - start << ','
       << wall << ',' << hwm << '\n';
}
#endif
#endif
