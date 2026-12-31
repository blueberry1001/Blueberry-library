#include <functional>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n >> q;
  using Item = std::pair<long long, int>;
  std::vector<Item> a;
  a.reserve(n + q);
  for (int i = 0; i < n; ++i) {
    long long x;
    std::cin >> x;
    a.emplace_back(x, i);
  }
  auto b = a;
  b.reserve(n + q);
  std::priority_queue<Item, std::vector<Item>, std::greater<Item>> lo(std::greater<Item>{}, std::move(a));
  std::priority_queue<Item> hi(std::less<Item>{}, std::move(b));
  std::vector<char> removed(n + q);
  auto extract = [&](auto& heap) {
    while (removed[heap.top().second]) heap.pop();
    std::cout << heap.top().first << '\n';
    removed[heap.top().second] = true;
    heap.pop();
  };
  while (q--) {
    int t;
    std::cin >> t;
    if (t == 0) {
      long long x;
      std::cin >> x;
      lo.emplace(x, n);
      hi.emplace(x, n++);
    } else if (t == 1) extract(lo);
    else extract(hi);
  }
}
