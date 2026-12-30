#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <atcoder/dsu>
#include "blueberry/graph/minimum-spanning-forest.hpp"
using namespace std;

using Edges = vector<tuple<int, int, long long>>;
using Queries = vector<pair<int, int>>;
constexpr int years = 200000;

vector<int> by_year(int n, auto year, bool count) {
  vector<int> ids(n);
  if (count) {
    vector<int> pos(years + 1);
    for (int i = 0; i < n; ++i) ++pos[year(i)];
    for (int y = years, sum = 0; y >= 0; --y) {
      int size = pos[y];
      pos[y] = sum; sum += size;
    }
    for (int i = 0; i < n; ++i) ids[pos[year(i)]++] = i;
  } else {
    iota(ids.begin(), ids.end(), 0);
    sort(ids.begin(), ids.end(), [&](int a, int b) { return year(a) > year(b); });
  }
  return ids;
}

vector<int> solve(int n, const Edges& e, const Queries& q, int method, bool count_q,
                  size_t& kept, clock_t& built, clock_t& ordered) {
  vector<int> ids, first;
  if (method == 1) ids = blueberry::minimum_spanning_forest(n, e).second;
  else if (method == 2) {
    ids.resize(e.size());
    first.assign(years + 1, -1);
    for (int i = 0; i < int(e.size()); ++i) {
      int y = -get<2>(e[i]);
      ids[i] = first[y]; first[y] = i;
    }
  } else ids = by_year(e.size(), [&](int i) { return -get<2>(e[i]); }, method == 3);
  built = clock();
  kept = ids.size();
  auto order = by_year(q.size(), [&](int i) { return q[i].second; }, count_q);
  ordered = clock();
  vector<int> ans(q.size());
  atcoder::dsu d(n);
  size_t pos = 0;
  int y = years;
  for (int i : order) {
    auto [v, w] = q[i];
    if (method == 2) {
      while (y > w)
        for (int j = first[y--]; j >= 0; j = ids[j]) d.merge(get<0>(e[j]), get<1>(e[j]));
    } else while (pos < ids.size() && get<2>(e[ids[pos]]) < -w) {
      const auto& [a, b, cost] = e[ids[pos++]];
      d.merge(a, b);
    }
    ans[i] = d.size(v);
    if (ans[i] == n) { pos = ids.size(); y = 0; }
  }
  return ans;
}

int main(int argc, char** argv) {
  int runs = argc > 1 ? atoi(argv[1]) : 16;
  int first = argc > 2 ? atoi(argv[2]) : 0;
  const char* methods[] = {"sort", "msf", "link", "count"};
  cout << "case,n,m,q,trial,edges,queries,kept,edge_us,query_us,sweep_us,total_us,checksum\n";
  for (string name : {"full", "dense", "isolates", "ties", "small"}) {
    int n = name == "dense" || name == "small" ? 1000 : 100000;
    int m = name == "small" ? 2000 : 200000, active = name == "isolates" ? n / 4 : n;
    Edges e(m);
    Queries q(m / 2);
    mt19937 rng(20261212);
    for (auto& [a, b, w] : e) {
      a = rng() % active; b = rng() % (active - 1); b += b >= a;
      w = name == "ties" ? 100001 + rng() % 4 : 1 + rng() % years;
      w = -w;
    }
    for (auto& [v, w] : q) {
      v = rng() % n;
      w = name == "ties" ? 100000 + rng() % 5 : rng() % (years + 1);
    }
    q[0].second = 0; q[1].second = years;
    vector<int> reference;
    for (int j = -1; j < runs; ++j) for (int k = 0; k < 8; ++k) {
      int r = j < 0 ? -1 : first + j;
      int t = (k + r + 1) % 8;
      if (r >= 0 && r / 8 % 2) t = 7 - t;
      size_t kept;
      clock_t start = clock(), built, ordered;
      auto ans = solve(n, e, q, t % 4, t >= 4, kept, built, ordered);
      clock_t done = clock();
      if (reference.empty()) reference = ans;
      if (ans != reference) abort();
      if (r < 0) continue;
      uint64_t hash = 0;
      for (int x : ans) hash = hash * 1000003 + x;
      auto us = [](clock_t ticks) { return ticks * 1000000LL / CLOCKS_PER_SEC; };
      cout << name << ',' << n << ',' << m << ',' << q.size() << ',' << r << ',' << methods[t % 4]
           << ',' << (t >= 4 ? "count" : "sort") << ',' << kept << ',' << us(built - start) << ','
           << us(ordered - built) << ',' << us(done - ordered) << ',' << us(done - start) << ',' << hash << '\n';
    }
  }
}
