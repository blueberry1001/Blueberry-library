#include <algorithm>
#include <iostream>
#include <vector>
#include "blueberry/data-structure/fast-set.hpp"

struct Entry {
  long long value;
  int query;
};

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n >> q;
  std::vector<Entry> entries;
  entries.reserve(n + q);
  for (int i = 0; i < n; ++i) {
    long long x;
    std::cin >> x;
    entries.push_back({x, -1});
  }
  std::vector<int> actions(q);
  for (int i = 0; i < q; ++i) {
    int t;
    std::cin >> t;
    if (t == 0) {
      long long x;
      std::cin >> x;
      entries.push_back({x, i});
    } else {
      actions[i] = -t;
    }
  }

  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    return a.value < b.value;
  });
  std::vector<long long> keys;
  std::vector<int> counts;
  keys.reserve(entries.size());
  counts.reserve(entries.size());
  for (const auto& [value, query] : entries) {
    if (keys.empty() || keys.back() != value) {
      keys.push_back(value);
      counts.push_back(0);
    }
    if (query < 0) ++counts.back();
    else actions[query] = static_cast<int>(keys.size()) - 1;
  }

  const int m = static_cast<int>(keys.size());
  blueberry::FastSet active(m);
  for (int i = 0; i < m; ++i) if (counts[i]) active.insert(i);
  for (int action : actions) {
    if (action >= 0) {
      if (counts[action]++ == 0) active.insert(action);
    } else {
      const int i = action == -1 ? active.next(0) : active.prev(m - 1);
      std::cout << keys[i] << '\n';
      if (--counts[i] == 0) active.erase(i);
    }
  }
}
