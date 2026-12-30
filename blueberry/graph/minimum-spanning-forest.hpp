#pragma once
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include <atcoder/dsu>

namespace blueberry {
template <class T>
std::pair<T, std::vector<int>> minimum_spanning_forest(int n, const std::vector<std::tuple<int, int, T>>& edges) {
  if (n <= 1 || edges.empty()) return {T{}, {}};
  const int m = static_cast<int>(edges.size());
  std::vector<int> order(m);
  bool sorted = false;
  if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
    if (m >= 8192) {
      auto key = [&](int i) {
        std::uint32_t w = static_cast<std::uint32_t>(std::get<2>(edges[i]));
        if constexpr (std::is_signed_v<T>) w ^= 0x80000000u;
        return w;
      };
      bool fits = true;
      std::uint32_t low = UINT32_MAX, high = 0;
      for (int i = 0; i < m; ++i) {
        if constexpr (sizeof(T) > 4) {
          const auto w = std::get<2>(edges[i]);
          if constexpr (std::is_signed_v<T>) {
            if (w < std::numeric_limits<std::int32_t>::min() || w > std::numeric_limits<std::int32_t>::max()) { fits = false; break; }
          } else if (w > UINT32_MAX) { fits = false; break; }
        }
        auto x = key(i);
        low = std::min(low, x); high = std::max(high, x);
      }
      auto prefix = [](auto& cnt) {
        int sum = 0;
        for (int& x : cnt) { const int c = x; x = sum; sum += c; }
      };
      auto binary = [&] {
        for (int i = 0; i < m; ++i) if (key(i) != low && key(i) != high) return false;
        return true;
      };
      if (fits && high == low) {
        std::iota(order.begin(), order.end(), 0);
        sorted = true;
      } else if (fits && (high - low <= 4095 || binary())) {
        auto counting = [&](int size, auto index) {
          std::vector<int> count(size);
          for (int i = 0; i < m; ++i) ++count[index(i)];
          prefix(count);
          for (int i = 0; i < m; ++i) order[count[index(i)]++] = i;
        };
        if (high - low <= 4095) counting(high - low + 1, [&](int i) { return key(i) - low; });
        else counting(2, [&](int i) { return key(i) == high; });
        sorted = true;
      } else if (fits) {
        const int shift = std::bit_width(high - low) - 8;
        int end[256]{};
        auto group = [&](int i) { return (key(i) - low) >> shift; };
        int width = 0;
        if (m >= n - 1 && (m >= 32768 || m / 8 >= n)) {
          for (int i = 0; i < m; ++i) ++end[group(i)];
          width = *std::max_element(end, end + 256);
        }
        auto radix = [&](auto& a, auto& b, int len, auto& count) {
          int bits = 0;
          for (auto& cnt : count) {
            if (cnt[(a[0].w >> bits) & 255] != len) {
              prefix(cnt);
              for (int i = 0; i < len; ++i) b[cnt[(a[i].w >> bits) & 255]++] = a[i];
              a.swap(b);
            }
            bits += 8;
          }
        };
        if (!width || width >= m / 4) {
          struct Key { std::uint32_t w; int id; };
          std::vector<Key> a(m), b(m);
          int count[4][256]{};
          for (int i = 0; i < m; ++i) {
            auto w = key(i) - low;
            a[i] = {w, i};
            for (int p = 0; p < 4; ++p) ++count[p][(w >> (8 * p)) & 255];
          }
          radix(a, b, m, count);
          for (int i = 0; i < m; ++i) order[i] = a[i].id;
        } else {
          prefix(end);
          for (int i = 0; i < m; ++i) order[end[group(i)]++] = i;
          struct Item { std::uint32_t w; int u, v, id; };
          std::vector<Item> a(width), b(width);
          atcoder::dsu dsu(n);
          T total{};
          std::vector<int> selected; selected.reserve(n - 1);
          int start = 0;
          for (int stop : end) {
            int len = stop - start;
            if (!len) continue;
            int count[3][256]{};
            for (int i = 0; i < len; ++i) {
              int id = order[start + i];
              auto w = key(id) - low;
              a[i] = {w, std::get<0>(edges[id]), std::get<1>(edges[id]), id};
              for (int p = 0; p < 3; ++p) ++count[p][(w >> (8 * p)) & 255];
            }
            radix(a, b, len, count);
            for (int i = 0; i < len; ++i) {
              const auto& e = a[i];
              int u = dsu.leader(e.u), v = dsu.leader(e.v);
              if (u == v) continue;
              dsu.merge(u, v); total += std::get<2>(edges[e.id]); selected.push_back(e.id);
              if (static_cast<int>(selected.size()) == n - 1) return {total, std::move(selected)};
            }
            start = stop;
          }
          return {total, std::move(selected)};
        }
        sorted = true;
      }
    }
  }
  if (!sorted) {
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return std::get<2>(edges[a]) < std::get<2>(edges[b]); });
  }
  atcoder::dsu dsu(n);
  T total{};
  std::vector<int> selected; selected.reserve(std::min(m, n - 1));
  for (int id : order) {
    const auto& [u, v, weight] = edges[id];
    int a = dsu.leader(u), b = dsu.leader(v);
    if (a == b) continue;
    dsu.merge(a, b); total += weight; selected.push_back(id);
    if (static_cast<int>(selected.size()) == n - 1) break;
  }
  return {total, std::move(selected)};
}
}
