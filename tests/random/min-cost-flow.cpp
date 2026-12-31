#include <algorithm>
#include <atcoder/mincostflow.hpp>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>
#include <tuple>
#include <vector>
#include "blueberry/graph/min-cost-flow.hpp"

using namespace std;

static void check_bflow_certificate(int n, const vector<long long>& b,
                                    const vector<tuple<int, int, long long, long long, long long>>& es,
                                    uint64_t seed, int case_id) {
  blueberry::MinCostFlow<long long, long long, __int128_t> mcf(n);
  for (int i = 0; i < n; ++i) if (b[i]) mcf.add_supply(i, b[i]);
  for (auto [u, v, l, r, c] : es) mcf.add_edge(u, v, l, r, c);
  auto res = mcf.b_flow();
  if (!res) return;
  vector<__int128_t> bal(n, 0);
  __int128_t total = 0;
  for (int i = 0; i < static_cast<int>(es.size()); ++i) {
    auto [u, v, l, r, c] = es[i];
    auto e = mcf.get_edge(i);
    if (e.flow < l || e.flow > r) {
      cerr << "cap fail seed=" << seed << " case=" << case_id << " edge=" << i << '\n';
      exit(1);
    }
    bal[u] += e.flow;
    bal[v] -= e.flow;
    total += static_cast<__int128_t>(e.flow) * c;
    if (u != v) {
      __int128_t rc = static_cast<__int128_t>(c) + mcf.potential(u) - mcf.potential(v);
      if (e.flow > l && rc > 0) {
        cerr << "cs>l fail seed=" << seed << " case=" << case_id << " edge=" << i << '\n';
        exit(1);
      }
      if (e.flow < r && rc < 0) {
        cerr << "cs<r fail seed=" << seed << " case=" << case_id << " edge=" << i << '\n';
        exit(1);
      }
    } else {
      if (e.flow > l && c > 0) exit(1);
      if (e.flow < r && c < 0) exit(1);
    }
  }
  for (int i = 0; i < n; ++i) if (bal[i] != b[i]) {
    cerr << "bal fail seed=" << seed << " case=" << case_id << " v=" << i << '\n';
    exit(1);
  }
  if (total != *res) {
    cerr << "cost fail seed=" << seed << " case=" << case_id << '\n';
    exit(1);
  }
}

static void check_bflow_feasibility_vs_acl(int n, const vector<long long>& b,
                                           const vector<tuple<int, int, long long, long long, long long>>& es,
                                           uint64_t seed, int case_id) {
  blueberry::MinCostFlow<long long, long long, __int128_t> mcf(n);
  for (int i = 0; i < n; ++i) if (b[i]) mcf.add_supply(i, b[i]);
  for (auto [u, v, l, r, c] : es) mcf.add_edge(u, v, l, r, c);
  auto res = mcf.b_flow();
  if (res) {
    check_bflow_certificate(n, b, es, seed, case_id);
    return;
  }
  vector<long long> rem = b;
  atcoder::mcf_graph<long long, long long> acl(n + 2);
  int S = n, T = n + 1;
  bool nonneg = true;
  for (auto [u, v, l, r, c] : es) {
    if (c < 0) { nonneg = false; break; }
    rem[u] -= l;
    rem[v] += l;
    if (u != v && r > l) acl.add_edge(u, v, r - l, c);
  }
  if (!nonneg) return;
  long long pos = 0, neg = 0;
  for (int i = 0; i < n; ++i) {
    if (rem[i] > 0) { acl.add_edge(S, i, rem[i], 0); pos += rem[i]; }
    else if (rem[i] < 0) { acl.add_edge(i, T, -rem[i], 0); neg -= rem[i]; }
  }
  if (pos != neg) return;
  auto [f, _] = acl.flow(S, T, pos);
  if (f == pos) {
    cerr << "false infeasible seed=" << seed << " case=" << case_id << '\n';
    exit(1);
  }
}

int main(int argc, char** argv) {
  const uint64_t seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 1;
  mt19937_64 rng(seed);
  {
    blueberry::MinCostFlow<long long, long long, __int128_t> empty(0);
    assert(empty.size() == 0);
    assert(empty.b_flow().value() == 0);
  }
  {
    blueberry::MinCostFlow<long long, long long, __int128_t> mcf(2);
    mcf.add_edge(0, 0, -5, 10, -3);
    mcf.add_edge(1, 1, -2, 7, 4);
    mcf.add_edge(0, 1, 3, 3, 5);
    mcf.add_supply(0, 3);
    mcf.add_demand(1, 3);
    assert(mcf.b_flow().value() == -23);
    assert(mcf.get_edge(0).flow == 10 && mcf.get_edge(1).flow == -2 && mcf.get_edge(2).flow == 3);
  }
  {
    blueberry::MinCostFlow<long long, long long, __int128_t> mcf(3);
    mcf.add_edge(0, 1, 0, 5, -10);
    mcf.add_edge(1, 2, 0, 5, -10);
    mcf.add_edge(2, 0, 0, 5, -10);
    assert(mcf.b_flow().value() == -150);
  }
  {
    blueberry::MinCostFlow<long long, long long, __int128_t> mcf(3);
    mcf.add_edge(0, 1, 0, 1000000000000LL, 1000000000000LL);
    mcf.add_supply(0, 1000000000000LL);
    mcf.add_demand(1, 1000000000000LL);
    __int128_t expected = static_cast<__int128_t>(1000000000000LL) * 1000000000000LL;
    assert(mcf.b_flow().value() == expected);
  }
  {
    blueberry::MinCostFlow<long long, long long, __int128_t> mcf(2);
    mcf.add_supply(0, 1);
    assert(!mcf.b_flow().has_value());
  }
  {
    blueberry::MinCostFlow<long long, long long> mcf(3);
    mcf.add_edge(0, 1, 5, 1);
    mcf.add_edge(0, 2, 10, -5);
    auto f = mcf.flow(0, 1, 9);
    assert(f.first == 5 && f.second == 5);
    blueberry::MinCostFlow<long long, long long> mcf2(3);
    mcf2.add_edge(0, 1, 5, 1);
    mcf2.add_edge(0, 2, 10, -5);
    auto s = mcf2.slope(0, 1, 9);
    assert(s.back() == f);
  }
  for (int tc = 0; tc < 80; ++tc) {
    const int n = 2 + static_cast<int>(rng() % 18);
    const int m = static_cast<int>(rng() % (n * 4 + 1));
    atcoder::mcf_graph<long long, long long> acl(n);
    blueberry::MinCostFlow<long long, long long> bb_flow(n);
    blueberry::MinCostFlow<long long, long long> bb_slope(n);
    for (int i = 0; i < m; ++i) {
      int u = static_cast<int>(rng() % n), v = static_cast<int>(rng() % n);
      long long cap = static_cast<long long>(rng() % 20);
      long long cost = static_cast<long long>(rng() % 15);
      acl.add_edge(u, v, cap, cost);
      bb_flow.add_edge(u, v, cap, cost);
      bb_slope.add_edge(u, v, cap, cost);
    }
    int s = static_cast<int>(rng() % n);
    int t = (s + 1 + static_cast<int>(rng() % (n - 1))) % n;
    long long lim = tc % 5 == 0 ? numeric_limits<long long>::max() : static_cast<long long>(rng() % 40);
    if (tc % 7 == 0) lim = static_cast<long long>(rng() % 10);
    auto acl_slope = acl.slope(s, t, lim);
    auto bb_s = bb_slope.slope(s, t, lim);
    auto bb_f = bb_flow.flow(s, t, lim);
    assert(bb_s == acl_slope);
    assert(bb_f == acl_slope.back());
    if (tc % 3 == 0) {
      auto acl_f2 = acl.flow(s, t, 20);
      auto bb_f2 = bb_flow.flow(s, t, 20);
      auto bb_s2 = bb_slope.flow(s, t, 20);
      assert(bb_f2 == acl_f2 && bb_s2 == acl_f2);
    }
  }
  for (int tc = 0; tc < 12; ++tc) {
    const int n = 60;
    atcoder::mcf_graph<long long, long long> acl(n);
    blueberry::MinCostFlow<long long, long long> bb_f(n);
    blueberry::MinCostFlow<long long, long long> bb_s(n);
    vector<long long> b(n, 0);
    vector<tuple<int, int, long long, long long, long long>> es;
    for (int i = 0; i + 1 < n; ++i) {
      long long cap = 1 + static_cast<long long>(rng() % 50);
      long long cost = static_cast<long long>(rng() % 100);
      acl.add_edge(i, i + 1, cap, cost);
      bb_f.add_edge(i, i + 1, cap, cost);
      bb_s.add_edge(i, i + 1, cap, cost);
      es.emplace_back(i, i + 1, 0, cap, tc % 2 ? cost : cost - 50);
    }
    for (int k = 0; k < 220; ++k) {
      int u = static_cast<int>(rng() % n), v = static_cast<int>(rng() % n);
      long long cap = 1 + static_cast<long long>(rng() % 30);
      long long cost = static_cast<long long>(rng() % 100);
      acl.add_edge(u, v, cap, cost);
      bb_f.add_edge(u, v, cap, cost);
      bb_s.add_edge(u, v, cap, cost);
      if (u != v) es.emplace_back(u, v, 0, cap, tc % 2 ? cost : cost - 50);
    }
    auto expected = acl.flow(0, n - 1);
    assert(bb_f.flow(0, n - 1) == expected);
    assert(bb_s.slope(0, n - 1).back() == expected);
    b[0] = 20;
    b[n - 1] = -20;
    check_bflow_feasibility_vs_acl(n, b, es, seed, 1000 + tc);
  }
  for (int tc = 0; tc < 30; ++tc) {
    const int n = 4 + static_cast<int>(rng() % 14);
    const int m = static_cast<int>(rng() % (n * 4 + 1));
    blueberry::MinCostFlow<long long, long long> bf(n), bs(n);
    for (int i = 0; i < m; ++i) {
      int u = static_cast<int>(rng() % n), v = static_cast<int>(rng() % n);
      if (u == v) continue;
      if (u > v) swap(u, v);
      long long cap = 1 + static_cast<long long>(rng() % 15);
      long long cost = static_cast<long long>(rng() % 21) - 10;
      bf.add_edge(u, v, cap, cost);
      bs.add_edge(u, v, cap, cost);
    }
    long long lim = tc % 4 == 0 ? numeric_limits<long long>::max() : static_cast<long long>(rng() % 30);
    assert(bf.flow(0, n - 1, lim) == bs.slope(0, n - 1, lim).back());
  }
  for (int tc = 0; tc < 80; ++tc) {
    const int n = 1 + static_cast<int>(rng() % 15);
    const int m = static_cast<int>(rng() % (n * 5 + 1));
    vector<long long> b(n, 0);
    vector<tuple<int, int, long long, long long, long long>> es;
    long long sum = 0;
    for (int i = 0; i + 1 < n; ++i) {
      b[i] = static_cast<long long>(rng() % 11) - 5;
      sum += b[i];
    }
    b[n - 1] = -sum;
    for (int i = 0; i < m; ++i) {
      int u = static_cast<int>(rng() % n), v = static_cast<int>(rng() % n);
      long long l = static_cast<long long>(rng() % 7) - 3;
      long long r = l + static_cast<long long>(rng() % 8);
      long long c = tc % 2 == 0 ? static_cast<long long>(rng() % 21) - 10 : static_cast<long long>(rng() % 11);
      es.emplace_back(u, v, l, r, c);
    }
    check_bflow_feasibility_vs_acl(n, b, es, seed, tc);
  }
}
