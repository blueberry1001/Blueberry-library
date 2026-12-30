#include <algorithm>
#include <iostream>
#include <iterator>
#include <set>
#include <vector>

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n >> q;
  std::vector<long long> a(n);
  for (auto& x : a) std::cin >> x;
  std::sort(a.begin(), a.end());
  std::multiset<long long> queue(a.begin(), a.end());
  while (q--) {
    int t;
    std::cin >> t;
    if (t == 0) {
      long long x;
      std::cin >> x;
      queue.insert(x);
    } else {
      auto it = t == 1 ? queue.begin() : std::prev(queue.end());
      std::cout << *it << '\n';
      queue.erase(it);
    }
  }
}
