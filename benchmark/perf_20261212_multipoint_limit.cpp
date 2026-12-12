#include <algorithm>
#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/multipoint-evaluation.hpp"
#include "blueberry/math/polynomial-interpolation.hpp"
#include "blueberry/math/polynomial-product.hpp"

int main() {
  using Mint = atcoder::modint998244353;
  using Vec = std::vector<Mint>;
  const int limit = (1 << 21) - 1;
  auto samples = [](const Vec& x, int n) {
    Vec y(x.size());
    for (int i = 0; i < static_cast<int>(x.size()); ++i)
      y[i] = x[i] == 1 ? Mint(n) : (x[i].pow(n) - 1) / (x[i] - 1);
    return y;
  };
  Vec x(1 << 20);
  for (int i = 0; i < static_cast<int>(x.size()); ++i) x[i] = i % 1009;
  const int n = limit - static_cast<int>(x.size());
  if (blueberry::multipoint_evaluation(Vec(n, 1), x) != samples(x, n)) return 1;
  std::cout << "evaluation passed" << std::endl;
  x.resize(limit);
  for (int i = 0; i < limit; ++i) x[i] = i;
  if (blueberry::polynomial_interpolation(x, samples(x, limit)) != Vec(limit, 1)) return 2;
  std::cout << "interpolation passed" << std::endl;
  const int d = 1 << 21;
  auto product = blueberry::polynomial_product<Mint>({Vec(d + 1, 1), Vec(d + 1, 1)});
  if (product.size() != 2 * d + 1) return 3;
  for (int i = 0; i <= 2 * d; ++i)
    if (product[i] != Mint(1 + std::min(i, 2 * d - i))) return 4;
  std::cout << "product passed" << std::endl;
}
