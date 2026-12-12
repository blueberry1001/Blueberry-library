#include "blueberry/data-structure/ordered-multiset.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <random>
#include <utility>
#include <vector>

void check(bool ok) { if (!ok) std::abort(); }
struct Item {
  int key;
  std::uint64_t a, b;
  Item(int k, std::uint64_t m, std::uint64_t c) : key(k), a(m), b(c) {}
};
struct Order {
  bool reverse;
  explicit Order(bool descending) : reverse(descending) {}
  bool operator()(const Item& x, const Item& y) const {
    check(x.key >= 0 && y.key >= 0);
    return reverse ? x.key / 4 > y.key / 4 : x.key / 4 < y.key / 4;
  }
};
Item unit() { return {-1, 1, 0}; }
Item op(const Item& x, const Item& y) {
  if (x.key == -1) return y;
  if (y.key == -1) return x;
  return {-2, y.a * x.a, y.a * x.b + y.b};
}
bool same(const Item& x, const Item& y) { return x.key == y.key && x.a == y.a && x.b == y.b; }
using Bag = blueberry::OrderedMultiset<Item, op, unit, Order>;

void verify(const Bag& bag, const std::vector<Item>& rows, Order order) {
  const int n = int(rows.size());
  check(bag.size() == n && bag.empty() == rows.empty());
  auto at = [&](const std::optional<Item>& value, int i) {
    if (i < 0 || i >= n) check(!value);
    else check(value && same(*value, rows[i]));
  };
  for (int i = -1; i <= n; ++i) at(bag.kth(i), i);
  for (int k = 3; k < 40; k += 4) {
    Item key(k, 0, 0);
    int first = int(std::lower_bound(rows.begin(), rows.end(), key, order) - rows.begin());
    int last = int(std::upper_bound(rows.begin(), rows.end(), key, order) - rows.begin());
    check(bag.rank(key) == first && bag.count(key) == last - first && bag.contains(key) == (first < last));
    at(bag.lower_bound(key), first);
    at(bag.upper_bound(key), last);
    at(bag.floor(key), last - 1);
  }
  for (int l = 0; l <= n; ++l) {
    Item result = unit();
    check(same(bag.prod(l, l), result));
    for (int r = l; r < n; ++r) {
      result = op(result, rows[r]);
      check(same(bag.prod(l, r + 1), result));
    }
    if (!l) check(same(bag.all_prod(), result));
  }
}

struct Sum { int key, weight; };
Sum combine(Sum a, Sum b) { return {a.key | b.key, a.weight + b.weight}; }
Sum zero() { return {0, 0}; }
struct ByKey {
  bool operator()(const Sum& a, const Sum& b) const { return a.key < b.key; }
  bool operator()(Sum&, const Sum&) const = delete;
};
struct CopyOnly {
  int x;
  explicit CopyOnly(int v) : x(v) {}
  CopyOnly(CopyOnly&&) = delete;
  CopyOnly(const CopyOnly&) = default;
  CopyOnly& operator=(const CopyOnly&) = default;
  bool operator<(const CopyOnly& b) const { return x < b.x; }
};
CopyOnly append(const CopyOnly& a, const CopyOnly& b) { return CopyOnly(a.x + b.x); }
CopyOnly empty_value() { return CopyOnly(0); }

int main(int argc, char** argv) {
  blueberry::OrderedMultiset<CopyOnly, append, empty_value> copies;
  for (int i = 0; i < 11; ++i) copies.insert(CopyOnly(i));
  check(copies.prod(1, 5).x == 10);
  check(copies.erase(CopyOnly(2)));
  check(copies.prod(1, 5).x == 13);
  const int maximum = std::numeric_limits<int>::max();
  blueberry::OrderedMultiset<Sum, combine, zero, ByKey> sums(ByKey{}, 9);
  const int weights[] = {0, -1, maximum, 1, 0};
  for (int i = 0; i < 5; ++i) sums.insert({i, weights[i]});
  check(sums.prod(1, 5).weight == maximum);
  check(sums.erase({3, 0}));
  check(sums.prod(1, 4).weight == maximum - 1);
  const auto seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 20261212;
  std::mt19937_64 rng(seed);
  for (bool descending : {false, true}) {
    Order order(descending);
    Bag bag(order, seed);
    std::vector<Item> rows;
    verify(bag, rows, order);
    for (int t = 0; t < 500; ++t) {
      int k = t < 48 ? 4 : 1 + int(rng() % 8);
      Item item(k * 4 + int(rng() % 3), 2 * (t % 17) + 1, t + 31);
      if (t < 24 || (t >= 48 && (rows.empty() || (rows.size() < 32 && rng() % 2)))) {
        bag.insert(item);
        rows.insert(std::upper_bound(rows.begin(), rows.end(), item, order), item);
      } else if (t >= 48 && !rows.empty() && rng() % 3 == 0) {
        int i = rng() % rows.size();
        bag.erase_kth(i);
        rows.erase(rows.begin() + i);
      } else {
        Item probe(4 * k + 3, 0, 0);
        auto it = std::find_if(rows.begin(), rows.end(), [&](const Item& v) { return v.key / 4 == k; });
        check(bag.erase(probe) == (it != rows.end()));
        if (it != rows.end()) rows.erase(it);
      }
      verify(bag, rows, order);
      if (t % 37 == 0) {
        Bag copy(bag), assigned{Order(!descending)};
        assigned.insert(item);
        assigned = bag;
        Bag moved(std::move(copy));
        check(copy.empty());
        copy.insert(item);
        check(copy.erase(item) && copy.empty());
        verify(assigned, rows, order);
        verify(moved, rows, order);
        moved.clear();
        Bag target{Order(!descending)};
        target.insert(item);
        target = std::move(assigned);
        Bag* alias = &target;
        target = *alias;
        target = std::move(*alias);
        verify(target, rows, order);
        target.insert(item);
        for (Bag* empty : {&moved, &assigned}) {
          check(empty->empty());
          empty->insert(item);
          empty->insert({0, 1, 0});
          check(empty->kth(0).value().key == (descending ? item.key : 0));
        }
        verify(bag, rows, order);
      }
    }
  }
}
