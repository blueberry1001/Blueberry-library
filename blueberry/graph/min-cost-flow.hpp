#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace blueberry {

template <class Cap = long long, class Cost = long long, class CostSum = Cost>
class MinCostFlow {
#if defined(__SIZEOF_INT128__)
  using Wide = __int128_t;
#else
  using Wide = CostSum;
#endif
  struct RawEdge {
    int from, to;
    Cap lower, upper, flow;
    Cost cost;
  };
  static constexpr std::int8_t Upper = -1, Tree = 0, Lower = 1;

 public:
  struct Edge {
    int from, to;
    Cap lower, cap, flow;
    Cost cost;
  };

  MinCostFlow() = default;
  explicit MinCostFlow(int n) : n_(n), supply_(n, Cap{}) {}

  int size() const { return n_; }

  int add_edge(int from, int to, Cap cap, Cost cost) {
    return add_edge(from, to, Cap{}, cap, cost);
  }
  int add_edge(int from, int to, Cap lower, Cap upper, Cost cost) {
    const int id = static_cast<int>(edges_.size());
    edges_.push_back({from, to, lower, upper, Cap{}, cost});
    return id;
  }

  void add_supply(int v, Cap amount) { supply_[v] += amount; }
  void add_demand(int v, Cap amount) { supply_[v] -= amount; }

  Edge get_edge(int i) const {
    const auto& e = edges_[i];
    return {e.from, e.to, e.lower, e.upper, e.flow, e.cost};
  }
  std::vector<Edge> edges() const {
    std::vector<Edge> out;
    out.reserve(edges_.size());
    for (const auto& e : edges_) out.push_back({e.from, e.to, e.lower, e.upper, e.flow, e.cost});
    return out;
  }

  CostSum potential(int v) const { return pot_[v]; }
  std::vector<CostSum> potentials() const { return pot_; }

  std::optional<CostSum> b_flow() {
    if (n_ == 0) {
      pot_.clear();
      Wide total = 0;
      for (auto& e : edges_) {
        e.flow = e.cost < Cost{} ? e.upper : e.lower;
        total += static_cast<Wide>(e.flow) * static_cast<Wide>(e.cost);
      }
      return static_cast<CostSum>(total);
    }
    std::vector<Wide> b(n_);
    for (int i = 0; i < n_; ++i) b[i] = static_cast<Wide>(supply_[i]);
    std::vector<int> eu, ev, map_id;
    std::vector<Wide> ecap, ecost;
    Wide fixed_cost = 0, max_cost = 0;
    const int m = static_cast<int>(edges_.size());
    eu.reserve(m);
    ev.reserve(m);
    ecap.reserve(m);
    ecost.reserve(m);
    map_id.reserve(m);
    for (int i = 0; i < m; ++i) {
      auto& e = edges_[i];
      if (e.from == e.to) {
        e.flow = e.cost < Cost{} ? e.upper : e.lower;
        fixed_cost += static_cast<Wide>(e.flow) * static_cast<Wide>(e.cost);
        continue;
      }
      const Wide span = static_cast<Wide>(e.upper) - static_cast<Wide>(e.lower);
      e.flow = e.lower;
      fixed_cost += static_cast<Wide>(e.lower) * static_cast<Wide>(e.cost);
      b[e.from] -= static_cast<Wide>(e.lower);
      b[e.to] += static_cast<Wide>(e.lower);
      if (span == 0) continue;
      eu.push_back(e.from);
      ev.push_back(e.to);
      ecap.push_back(span);
      ecost.push_back(static_cast<Wide>(e.cost));
      map_id.push_back(i);
      const Wide ac = e.cost < Cost{} ? -static_cast<Wide>(e.cost) : static_cast<Wide>(e.cost);
      if (ac > max_cost) max_cost = ac;
    }
    Wide sum_b = 0, sum_pos = 0;
    bool flow_i64 = true;
    for (int i = 0; i < n_; ++i) {
      sum_b += b[i];
      if (b[i] > 0) sum_pos += b[i];
    }
    if (sum_b != 0) return std::nullopt;
    const Wide artif_cap = sum_pos + 1;
    const Wide artif_cost = static_cast<Wide>(1) + static_cast<Wide>(n_) * max_cost;
    const Wide lim = static_cast<Wide>(std::numeric_limits<std::int64_t>::max() / 8);
    if (artif_cap > lim) flow_i64 = false;
    for (Wide c : ecap) if (c > lim) flow_i64 = false;
    const bool pi_i64 = artif_cost <= lim && max_cost <= lim;
    std::vector<Wide> eflow(eu.size());
    std::vector<Wide> pi_out(n_);
    bool ok;
    if (flow_i64 && pi_i64)
      ok = solve_simplex<std::int64_t, std::int64_t>(n_, eu, ev, ecap, ecost, b, artif_cap, artif_cost, eflow, pi_out);
    else
      ok = solve_simplex<Wide, Wide>(n_, eu, ev, ecap, ecost, b, artif_cap, artif_cost, eflow, pi_out);
    if (!ok) return std::nullopt;
    Wide total = fixed_cost;
    for (std::size_t i = 0; i < map_id.size(); ++i) {
      const Cap f = static_cast<Cap>(eflow[i]);
      edges_[map_id[i]].flow = static_cast<Cap>(edges_[map_id[i]].flow + f);
      total += static_cast<Wide>(eflow[i]) * ecost[i];
    }
    pot_.resize(n_);
    for (int i = 0; i < n_; ++i) pot_[i] = static_cast<CostSum>(pi_out[i]);
    return static_cast<CostSum>(total);
  }

  std::pair<Cap, CostSum> flow(int s, int t) {
    return flow(s, t, std::numeric_limits<Cap>::max());
  }
  std::pair<Cap, CostSum> flow(int s, int t, Cap flow_limit) {
    if (flow_limit <= Cap{}) return {Cap{}, CostSum{}};
    if (flow_limit <= static_cast<Cap>(8)) return slope(s, t, flow_limit).back();
    Wide out_cap = 0, max_cost = 0;
    const int m = static_cast<int>(edges_.size());
    std::vector<int> eu, ev, map_id;
    std::vector<Wide> ecap, ecost;
    std::vector<std::int8_t> erev;
    eu.reserve(m + 1);
    ev.reserve(m + 1);
    ecap.reserve(m + 1);
    ecost.reserve(m + 1);
    map_id.reserve(m + 1);
    erev.reserve(m + 1);
    for (int i = 0; i < m; ++i) {
      const auto& e = edges_[i];
      if (e.from == e.to) continue;
      const Wide fwd = static_cast<Wide>(e.upper) - static_cast<Wide>(e.flow);
      const Wide bwd = static_cast<Wide>(e.flow) - static_cast<Wide>(e.lower);
      const Wide ac = e.cost < Cost{} ? -static_cast<Wide>(e.cost) : static_cast<Wide>(e.cost);
      if (fwd > 0) {
        if (ac > max_cost) max_cost = ac;
        if (e.from == s) out_cap += fwd;
        eu.push_back(e.from);
        ev.push_back(e.to);
        ecap.push_back(fwd);
        ecost.push_back(static_cast<Wide>(e.cost));
        map_id.push_back(i);
        erev.push_back(0);
      }
      if (bwd > 0) {
        if (ac > max_cost) max_cost = ac;
        if (e.to == s) out_cap += bwd;
        eu.push_back(e.to);
        ev.push_back(e.from);
        ecap.push_back(bwd);
        ecost.push_back(-static_cast<Wide>(e.cost));
        map_id.push_back(i);
        erev.push_back(1);
      }
    }
    const Wide eff = std::min(static_cast<Wide>(flow_limit), out_cap);
    if (eff <= 0) return {Cap{}, CostSum{}};
    const Wide big_m = static_cast<Wide>(1) + static_cast<Wide>(n_) * max_cost;
    const int bypass = static_cast<int>(eu.size());
    eu.push_back(s);
    ev.push_back(t);
    ecap.push_back(eff);
    ecost.push_back(big_m);
    std::vector<Wide> b(n_, 0);
    b[s] = eff;
    b[t] = -eff;
    const Wide lim = static_cast<Wide>(std::numeric_limits<std::int64_t>::max() / 8);
    bool flow_i64 = eff <= lim;
    for (Wide c : ecap) if (c > lim) flow_i64 = false;
    const bool pi_i64 = static_cast<Wide>(2) * big_m <= lim && max_cost <= lim;
    std::vector<Wide> eflow(eu.size());
    std::vector<Wide> pi_out(n_);
    bool ok;
    if (flow_i64 && pi_i64)
      ok = solve_simplex<std::int64_t, std::int64_t>(n_, eu, ev, ecap, ecost, b, eff + 1, big_m, eflow, pi_out, bypass);
    else
      ok = solve_simplex<Wide, Wide>(n_, eu, ev, ecap, ecost, b, eff + 1, big_m, eflow, pi_out, bypass);
    if (!ok) throw std::logic_error("MinCostFlow::flow simplex failed");
    const Wide pushed = eff - eflow[bypass];
    Wide pushed_cost = 0;
    for (int i = 0; i < bypass; ++i) {
      if (eflow[i] == 0) continue;
      const Cap d = static_cast<Cap>(eflow[i]);
      if (erev[i]) edges_[map_id[i]].flow = static_cast<Cap>(edges_[map_id[i]].flow - d);
      else edges_[map_id[i]].flow = static_cast<Cap>(edges_[map_id[i]].flow + d);
      pushed_cost += eflow[i] * ecost[i];
    }
    return {static_cast<Cap>(pushed), static_cast<CostSum>(pushed_cost)};
  }

  std::vector<std::pair<Cap, CostSum>> slope(int s, int t) {
    return slope(s, t, std::numeric_limits<Cap>::max());
  }
  std::vector<std::pair<Cap, CostSum>> slope(int s, int t, Cap flow_limit) {
    const int m = static_cast<int>(edges_.size());
    struct CEdge {
      int to, rev;
      Cap cap;
      CostSum cost;
    };
    std::vector<int> deg(n_, 0), eidx(m, -1), ridx(m, -1);
    for (int i = 0; i < m; ++i) {
      const auto& e = edges_[i];
      if (e.from == e.to) continue;
      eidx[i] = deg[e.from]++;
      ridx[i] = deg[e.to]++;
    }
    std::vector<int> head(n_ + 1, 0);
    for (int i = 0; i < n_; ++i) head[i + 1] = head[i] + deg[i];
    std::vector<CEdge> g(head[n_]);
    bool has_neg = false;
    for (int i = 0; i < m; ++i) {
      const auto& e = edges_[i];
      if (e.from == e.to) continue;
      const int u = head[e.from] + eidx[i];
      const int v = head[e.to] + ridx[i];
      const Cap fwd = static_cast<Cap>(e.upper - e.flow);
      const Cap bwd = static_cast<Cap>(e.flow - e.lower);
      eidx[i] = u;
      ridx[i] = v;
      g[u] = {e.to, v, fwd, static_cast<CostSum>(e.cost)};
      g[v] = {e.from, u, bwd, -static_cast<CostSum>(e.cost)};
      if ((fwd > Cap{} && e.cost < Cost{}) || (bwd > Cap{} && e.cost > Cost{})) has_neg = true;
    }
    std::vector<CostSum> dual(n_, CostSum{}), dist(n_);
    if (has_neg) {
      const CostSum inf = std::numeric_limits<CostSum>::max() / 4;
      std::fill(dual.begin(), dual.end(), inf);
      std::vector<int> q{s};
      std::vector<std::uint8_t> inq(n_, 0);
      dual[s] = CostSum{};
      inq[s] = 1;
      for (std::size_t qi = 0; qi < q.size(); ++qi) {
        const int u = q[qi];
        inq[u] = 0;
        for (int ei = head[u]; ei < head[u + 1]; ++ei) {
          const auto& e = g[ei];
          if (e.cap <= Cap{}) continue;
          const CostSum nd = dual[u] + e.cost;
          if (nd < dual[e.to]) {
            dual[e.to] = nd;
            if (!inq[e.to]) {
              inq[e.to] = 1;
              q.push_back(e.to);
            }
          }
        }
      }
      for (int i = 0; i < n_; ++i) if (dual[i] == inf) dual[i] = CostSum{};
    }
    std::vector<int> que_min, iter(n_);
    std::vector<std::uint8_t> vis(n_), on_stack(n_);
    struct Item {
      CostSum key;
      int v;
    };
    std::array<std::vector<Item>, 65> buckets;
    std::uint64_t hi_mask = 0;
    std::vector<Item> heap;
    auto dual_ref = [&]() -> bool {
      const CostSum inf = std::numeric_limits<CostSum>::max();
      std::fill(dist.begin(), dist.end(), inf);
      std::fill(vis.begin(), vis.end(), 0);
      que_min.clear();
      dist[s] = CostSum{};
      que_min.push_back(s);
      if constexpr (std::numeric_limits<CostSum>::is_integer && sizeof(CostSum) <= 8) {
        using U = std::make_unsigned_t<CostSum>;
        buckets[0].clear();
        while (hi_mask) {
          const int b = std::countr_zero(hi_mask) + 1;
          hi_mask &= hi_mask - 1;
          buckets[b].clear();
        }
        U last = 0;
        std::size_t bsz = 0;
        auto push_r = [&](CostSum key, int v) {
          const std::uint64_t x = static_cast<std::uint64_t>(static_cast<U>(key) ^ last);
          const int b = std::bit_width(x);
          buckets[b].push_back({key, v});
          if (b) hi_mask |= std::uint64_t{1} << (b - 1);
          ++bsz;
        };
        while (!que_min.empty() || bsz > 0) {
          int v;
          if (!que_min.empty()) {
            v = que_min.back();
            que_min.pop_back();
          } else {
            if (buckets[0].empty()) {
              const int idx = std::countr_zero(hi_mask) + 1;
              hi_mask &= hi_mask - 1;
              CostSum mn = buckets[idx][0].key;
              for (const auto& it : buckets[idx]) if (it.key < mn) mn = it.key;
              last = static_cast<U>(mn);
              for (const auto& it : buckets[idx]) {
                const std::uint64_t x = static_cast<std::uint64_t>(static_cast<U>(it.key) ^ last);
                const int b = std::bit_width(x);
                buckets[b].push_back(it);
                if (b) hi_mask |= std::uint64_t{1} << (b - 1);
              }
              buckets[idx].clear();
            }
            v = buckets[0].back().v;
            buckets[0].pop_back();
            --bsz;
          }
          if (vis[v]) continue;
          vis[v] = 1;
          if (v == t) break;
          const CostSum dual_v = dual[v], dist_v = dist[v];
          for (int ei = head[v]; ei < head[v + 1]; ++ei) {
            const auto& e = g[ei];
            if (e.cap <= Cap{}) continue;
            const CostSum rc = e.cost - dual[e.to] + dual_v;
            if (dist[e.to] - dist_v > rc) {
              const CostSum nd = dist_v + rc;
              dist[e.to] = nd;
              if (nd == dist_v) que_min.push_back(e.to);
              else push_r(nd, e.to);
            }
          }
        }
      } else {
        heap.clear();
        auto cmp = [](const Item& a, const Item& b) { return a.key > b.key; };
        while (!que_min.empty() || !heap.empty()) {
          int v;
          if (!que_min.empty()) {
            v = que_min.back();
            que_min.pop_back();
          } else {
            std::pop_heap(heap.begin(), heap.end(), cmp);
            v = heap.back().v;
            heap.pop_back();
          }
          if (vis[v]) continue;
          vis[v] = 1;
          if (v == t) break;
          const CostSum dual_v = dual[v], dist_v = dist[v];
          for (int ei = head[v]; ei < head[v + 1]; ++ei) {
            const auto& e = g[ei];
            if (e.cap <= Cap{}) continue;
            const CostSum rc = e.cost - dual[e.to] + dual_v;
            if (dist[e.to] - dist_v > rc) {
              const CostSum nd = dist_v + rc;
              dist[e.to] = nd;
              if (nd == dist_v) que_min.push_back(e.to);
              else {
                heap.push_back({nd, e.to});
                std::push_heap(heap.begin(), heap.end(), cmp);
              }
            }
          }
        }
      }
      if (!vis[t]) return false;
      const CostSum dt = dist[t];
      for (int v = 0; v < n_; ++v) if (vis[v]) dual[v] -= dt - dist[v];
      return true;
    };
    auto dfs = [&](auto&& self, int u, Cap limit) -> Cap {
      if (u == t || limit == Cap{}) return limit;
      on_stack[u] = 1;
      Cap pushed = Cap{};
      const CostSum du = dual[u];
      for (int& ei = iter[u]; ei < head[u + 1]; ++ei) {
        auto& e = g[ei];
        if (e.cap <= Cap{} || on_stack[e.to]) continue;
        if (e.cost + du - dual[e.to] != CostSum{}) continue;
        const Cap tr = self(self, e.to, std::min(limit - pushed, e.cap));
        if (tr > Cap{}) {
          e.cap -= tr;
          g[e.rev].cap += tr;
          pushed += tr;
          if (pushed == limit) break;
        }
      }
      on_stack[u] = 0;
      return pushed;
    };
    Cap total_flow = Cap{};
    CostSum total_cost = CostSum{};
    std::vector<std::pair<Cap, CostSum>> res{{Cap{}, CostSum{}}};
    bool has_prev = false;
    CostSum prev_cpf = CostSum{};
    while (total_flow < flow_limit) {
      if (!dual_ref()) break;
      for (int i = 0; i < n_; ++i) iter[i] = head[i];
      std::fill(on_stack.begin(), on_stack.end(), 0);
      const Cap cpf_cap = flow_limit - total_flow;
      const Cap c = dfs(dfs, s, cpf_cap);
      if (c <= Cap{}) break;
      const CostSum d = dual[t] - dual[s];
      total_flow += c;
      total_cost += static_cast<CostSum>(c) * d;
      if (has_prev && prev_cpf == d) res.pop_back();
      res.push_back({total_flow, total_cost});
      prev_cpf = d;
      has_prev = true;
    }
    for (int i = 0; i < m; ++i) {
      if (eidx[i] != -1) edges_[i].flow = static_cast<Cap>(edges_[i].upper - g[eidx[i]].cap);
    }
    return res;
  }

 private:
  template <class FlowT, class PiT>
  static bool solve_simplex(int n, const std::vector<int>& eu, const std::vector<int>& ev,
                            const std::vector<Wide>& ecap, const std::vector<Wide>& ecost,
                            const std::vector<Wide>& b, Wide artif_cap, Wide artif_cost,
                            std::vector<Wide>& eflow, std::vector<Wide>& pi_out,
                            int bypass_arc = -1) {
    const int real_m = static_cast<int>(eu.size());
    const int total_m = bypass_arc >= 0 ? real_m : real_m + n;
    const int root = bypass_arc >= 0 ? -1 : n;
    const int nv = bypass_arc >= 0 ? n : n + 1;
    std::vector<int> u(total_m), v(total_m);
    std::vector<FlowT> cap(total_m), flow(total_m, 0);
    std::vector<PiT> cost(total_m);
    std::vector<std::int8_t> state(total_m, Lower);
    for (int e = 0; e < real_m; ++e) {
      u[e] = eu[e];
      v[e] = ev[e];
      cap[e] = static_cast<FlowT>(ecap[e]);
      cost[e] = static_cast<PiT>(ecost[e]);
    }
    std::vector<int> parent(nv, -1), pred(nv, -1), thread(nv), rev_thread(nv), succ_num(nv), last_succ(nv);
    std::vector<std::int8_t> pred_dir(nv, 0);
    std::vector<PiT> pi(nv, 0);
    if (bypass_arc >= 0) {
      const int s = eu[bypass_arc], t = ev[bypass_arc];
      const FlowT eff = static_cast<FlowT>(ecap[bypass_arc]);
      const PiT big_m = static_cast<PiT>(artif_cost);
      const PiT dummy_m = static_cast<PiT>(2) * big_m;
      cap[bypass_arc] = static_cast<FlowT>(artif_cap);
      flow[bypass_arc] = eff;
      state[bypass_arc] = Tree;
      std::vector<int> dummy(n);
      int pos = 0;
      for (int i = 0; i < n; ++i) if (i != t && i != s) dummy[pos++] = i;
      int next_arc_id = total_m;
      u.resize(total_m + n - 2);
      v.resize(total_m + n - 2);
      cap.resize(total_m + n - 2);
      flow.resize(total_m + n - 2, 0);
      cost.resize(total_m + n - 2);
      state.resize(total_m + n - 2, Tree);
      const FlowT acap = static_cast<FlowT>(artif_cap);
      parent[t] = -1;
      pred[t] = -1;
      pred_dir[t] = 0;
      pi[t] = 0;
      succ_num[t] = n;
      parent[s] = t;
      pred[s] = bypass_arc;
      pred_dir[s] = -1;
      pi[s] = -big_m;
      succ_num[s] = 1;
      last_succ[s] = s;
      thread[t] = s;
      rev_thread[s] = t;
      int prev = s;
      for (int idx = 0; idx < pos; ++idx) {
        const int x = dummy[idx];
        const int e = next_arc_id++;
        u[e] = x;
        v[e] = t;
        cap[e] = acap;
        flow[e] = 0;
        cost[e] = dummy_m;
        state[e] = Tree;
        parent[x] = t;
        pred[x] = e;
        pred_dir[x] = -1;
        pi[x] = -dummy_m;
        succ_num[x] = 1;
        last_succ[x] = x;
        thread[prev] = x;
        rev_thread[x] = prev;
        prev = x;
      }
      thread[prev] = t;
      rev_thread[t] = prev;
      last_succ[t] = prev;
    } else {
      const FlowT acap = static_cast<FlowT>(artif_cap);
      const PiT acost = static_cast<PiT>(artif_cost);
      parent[root] = -1;
      pred[root] = -1;
      pred_dir[root] = 0;
      pi[root] = 0;
      succ_num[root] = n + 1;
      last_succ[root] = n - 1;
      thread[root] = 0;
      rev_thread[0] = root;
      for (int i = 0; i < n; ++i) {
        const int e = real_m + i;
        parent[i] = root;
        pred[i] = e;
        state[e] = Tree;
        cap[e] = acap;
        cost[e] = acost;
        if (b[i] >= 0) {
          u[e] = i;
          v[e] = root;
          flow[e] = static_cast<FlowT>(b[i]);
          pred_dir[i] = -1;
          pi[i] = -acost;
        } else {
          u[e] = root;
          v[e] = i;
          flow[e] = static_cast<FlowT>(-b[i]);
          pred_dir[i] = 1;
          pi[i] = acost;
        }
        succ_num[i] = 1;
        last_succ[i] = i;
        thread[i] = i + 1 < n ? i + 1 : root;
        rev_thread[thread[i]] = i;
      }
    }
    const int all_m = static_cast<int>(u.size());
    int sq = 32;
    while (sq < all_m / sq) ++sq;
    const int block_size = sq;
    int next_arc = 0;
    auto link = [&](int a, int c) {
      thread[a] = c;
      rev_thread[c] = a;
    };
    auto find_entering = [&]() -> int {
      int best = -1;
      PiT best_rc = 0;
      int cnt = block_size;
      const int start = next_arc;
      for (int e = start; e < all_m; ++e) {
        const PiT rc = static_cast<PiT>(state[e]) * (cost[e] + pi[u[e]] - pi[v[e]]);
        if (rc < best_rc) {
          best_rc = rc;
          best = e;
        }
        if (--cnt == 0) {
          if (best != -1) {
            next_arc = e + 1 == all_m ? 0 : e + 1;
            return best;
          }
          cnt = block_size;
        }
      }
      if (best != -1) {
        next_arc = 0;
        return best;
      }
      for (int e = 0; e < start; ++e) {
        const PiT rc = static_cast<PiT>(state[e]) * (cost[e] + pi[u[e]] - pi[v[e]]);
        if (rc < best_rc) {
          best_rc = rc;
          best = e;
        }
        if (--cnt == 0) {
          if (best != -1) {
            next_arc = e + 1;
            return best;
          }
          cnt = block_size;
        }
      }
      return best;
    };
    while (true) {
      const int in_arc = find_entering();
      if (in_arc == -1) break;
      const int p = state[in_arc] == Lower ? u[in_arc] : v[in_arc];
      const int q = state[in_arc] == Lower ? v[in_arc] : u[in_arc];
      int a = p, bnode = q;
      while (a != bnode) {
        if (succ_num[a] < succ_num[bnode]) a = parent[a];
        else bnode = parent[bnode];
      }
      const int join = a;
      FlowT delta = cap[in_arc];
      int side = 0, u_out = -1;
      for (int x = p; x != join; x = parent[x]) {
        const int e = pred[x];
        const FlowT d = pred_dir[x] == 1 ? cap[e] - flow[e] : flow[e];
        if (d < delta) {
          delta = d;
          u_out = x;
          side = 1;
        }
      }
      for (int x = q; x != join; x = parent[x]) {
        const int e = pred[x];
        const FlowT d = pred_dir[x] == -1 ? cap[e] - flow[e] : flow[e];
        if (d <= delta) {
          delta = d;
          u_out = x;
          side = 2;
        }
      }
      if (delta > 0) {
        flow[in_arc] += state[in_arc] == Lower ? delta : -delta;
        for (int x = p; x != join; x = parent[x]) {
          flow[pred[x]] += pred_dir[x] == 1 ? delta : -delta;
        }
        for (int x = q; x != join; x = parent[x]) {
          flow[pred[x]] += pred_dir[x] == -1 ? delta : -delta;
        }
      }
      if (side == 0) {
        state[in_arc] = static_cast<std::int8_t>(-state[in_arc]);
        continue;
      }
      const int out_arc = pred[u_out];
      const int u_new = side == 1 ? p : q;
      const int v_new = side == 1 ? q : p;
      const int v_out = parent[u_out];
      const std::int8_t new_dir = u[in_arc] == u_new ? -1 : 1;
      const PiT target_pi = new_dir == -1 ? pi[v_new] - cost[in_arc] : pi[v_new] + cost[in_arc];
      const PiT pi_delta = target_pi - pi[u_new];
      state[in_arc] = Tree;
      state[out_arc] = flow[out_arc] == 0 ? Lower : Upper;
      const int old_num = succ_num[u_out];
      const int old_last_all = last_succ[u_out];
      const int prev_all = rev_thread[u_out];
      const int after_all = thread[old_last_all];
      link(prev_all, after_all);
      for (int x = v_out; x != -1; x = parent[x]) {
        succ_num[x] -= old_num;
        if (last_succ[x] == old_last_all) last_succ[x] = prev_all;
      }
      const int before_tail = thread[v_new];
      int tail = v_new;
      int cur = u_new, par_new = v_new;
      int np = in_arc;
      std::int8_t nd = new_dir;
      int prev_last = -1, prev_num = 0;
      int saved_left = -1, saved_right = -1;
      while (true) {
        const int next_cur = parent[cur];
        const int next_pred = pred[cur];
        const std::int8_t next_dir = static_cast<std::int8_t>(-pred_dir[cur]);
        const int orig_last = last_succ[cur];
        const int orig_num = succ_num[cur];
        const bool is_last = cur == u_out;
        const int next_left = is_last ? -1 : rev_thread[cur];
        const int next_right = is_last ? -1 : (orig_last == prev_last ? saved_right : thread[orig_last]);
        int piece_last = orig_last;
        if (prev_last != -1) {
          if (orig_last == prev_last) {
            piece_last = saved_left;
          } else {
            link(saved_left, saved_right);
            piece_last = orig_last;
          }
        }
        link(tail, cur);
        tail = piece_last;
        parent[cur] = par_new;
        pred[cur] = np;
        pred_dir[cur] = nd;
        succ_num[cur] = old_num - prev_num;
        if (is_last) break;
        prev_last = orig_last;
        prev_num = orig_num;
        saved_left = next_left;
        saved_right = next_right;
        par_new = cur;
        cur = next_cur;
        np = next_pred;
        nd = next_dir;
      }
      link(tail, before_tail);
      for (int x = u_out; x != v_new; x = parent[x]) last_succ[x] = tail;
      for (int x = v_new; x != -1; x = parent[x]) {
        succ_num[x] += old_num;
        if (last_succ[x] == v_new) last_succ[x] = tail;
      }
      if (pi_delta != 0) {
        const int stop = thread[last_succ[u_new]];
        for (int x = u_new; x != stop; x = thread[x]) pi[x] += pi_delta;
      }
    }
    for (int e = real_m; e < all_m; ++e) if (flow[e] != 0) return false;
    for (int e = 0; e < real_m; ++e) eflow[e] = static_cast<Wide>(flow[e]);
    const PiT shift = bypass_arc >= 0 ? 0 : pi[0];
    for (int i = 0; i < n; ++i) pi_out[i] = static_cast<Wide>(pi[i] - shift);
    return true;
  }

  int n_ = 0;
  std::vector<Cap> supply_;
  std::vector<RawEdge> edges_;
  std::vector<CostSum> pot_;
};

}  // namespace blueberry
