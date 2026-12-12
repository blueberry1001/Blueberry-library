#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <atcoder/modint>
#include "blueberry/math/fraction.hpp"
#include "blueberry/math/matrix.hpp"

template<int P>
void enumerate(int n) {
  using T = atcoder::static_modint<P>;
  int count = 1;
  for (int i = 0; i < n * n; ++i) count *= P;
  for (int code = 0; code < count; ++code) {
    blueberry::Matrix<T> a(n, n);
    int value = code;
    for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
      a(i, j) = value % P;
      value /= P;
    }
    auto inv = a.inv();
    if (bool(inv) != (a.rank() == n)) std::abort();
    if (!inv) continue;
    for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
      T x = 0, y = 0;
      for (int k = 0; k < n; ++k) {
        x += a(i,k) * (*inv)(k,j);
        y += (*inv)(i,k) * a(k,j);
      }
      if (x != T(i == j) || y != x) std::abort();
    }
  }
  std::cout << count << " matrices over F" << P << " passed\n";
}

int main() {
  enumerate<2>(4);
  enumerate<3>(3);
  using F = blueberry::Fraction;
  constexpr auto m = INT64_MAX;
  const F a[3][3] = {{1,m,m}, {0,1,1}, {0,0,F(1,m)}};
  const F b[3][3] = {{1,-m,0}, {0,1,-m}, {0,0,m}};
  blueberry::Matrix<F> mat(3,3);
  for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) mat(i,j) = a[i][j];
  const auto inverse = mat.inv();
  for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
    if (!inverse || (*inverse)(i,j) != b[i][j] || mat(i,j) != a[i][j]) {
      std::cerr << "Fraction inverse mismatch i=" << i << " j=" << j << '\n';
      std::exit(1);
    }
  std::cout << "Fraction passed\n";
}
