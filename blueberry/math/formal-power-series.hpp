#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include <atcoder/convolution>

namespace blueberry {

namespace fps_detail {

template <class Mint>
inline void ntt(std::vector<Mint>& a) {
  if constexpr ((Mint::mod() - 1) % 4 == 0) atcoder::internal::butterfly(a);
  else if (a.size() == 2) {
    const Mint x = a[0];
    a[0] += a[1];
    a[1] = x - a[1];
  }
}

template <class Mint>
inline void intt_raw(std::vector<Mint>& a) {
  if constexpr ((Mint::mod() - 1) % 4 == 0) atcoder::internal::butterfly_inv(a);
  else ntt(a);
}

template <class Mint>
inline void intt(std::vector<Mint>& a) {
  intt_raw(a);
  const Mint inv_size = -Mint((Mint::mod() - 1) / static_cast<int>(a.size()));
  for (Mint& value : a) value *= inv_size;
}

template <class Mint>
std::optional<Mint> mod_sqrt(Mint value) {
  const std::int64_t mod = Mint::mod();
  if (value == Mint(0)) return Mint(0);
  if (mod == 2) return value;
  if (mod % 4 == 3) {
    const Mint root = value.pow((mod + 1) / 4);
    if (root * root != value) return std::nullopt;
    return root;
  }
  const int twos = std::countr_zero(static_cast<unsigned>(mod - 1));
  const auto q = (mod - 1) >> twos;
  const Mint half = value.pow(q / 2);
  Mint x = value * half, t = x * half, quartic = t;
  for (int i = 2; i < twos; ++i) quartic *= quartic;
  if (quartic != Mint(1) && quartic != Mint(-1)) return std::nullopt;
  Mint c = Mint(atcoder::internal::primitive_root<Mint::mod()>).pow(q);
  int order = twos;
  while (t != Mint(1)) {
    int i = 1;
    Mint t2 = t * t;
    while (t2 != Mint(1)) {
      t2 *= t2;
      ++i;
      if (i == order) return std::nullopt;
    }
    Mint b = c;
    for (int j = 0; j < order - i - 1; ++j) b *= b;
    x *= b;
    const Mint b2 = b * b;
    t *= b2;
    c = b2;
    order = i;
  }
  const Mint other = -x;
  return x.val() <= other.val() ? x : other;
}

}

template <class Mint>
struct FormalPowerSeries : std::vector<Mint> {
  using Base = std::vector<Mint>;
  using FPS = FormalPowerSeries<Mint>;
  using Sparse = std::vector<std::pair<int, Mint>>;
  using Base::Base;
  using Base::operator=;

  FPS pre(int degree) const {
    if (degree <= 0) return {};
    FPS result(this->begin(), this->begin() + std::min<int>(this->size(), degree));
    result.resize(degree, Mint(0));
    return result;
  }

  FPS rev(int degree = -1) const {
    if (degree < 0) degree = static_cast<int>(this->size());
    FPS result = pre(degree);
    std::reverse(result.begin(), result.end());
    return result;
  }

  void shrink() {
    while (!this->empty() && this->back() == Mint(0)) this->pop_back();
  }

  FPS& operator+=(const FPS& rhs) {
    if (rhs.size() > this->size()) this->resize(rhs.size(), Mint(0));
    for (int i = 0; i < static_cast<int>(rhs.size()); ++i) (*this)[i] += rhs[i];
    return *this;
  }

  FPS& operator-=(const FPS& rhs) {
    if (rhs.size() > this->size()) this->resize(rhs.size(), Mint(0));
    for (int i = 0; i < static_cast<int>(rhs.size()); ++i) (*this)[i] -= rhs[i];
    return *this;
  }

  FPS& operator+=(const Mint& value) {
    if (this->empty()) this->resize(1, Mint(0));
    (*this)[0] += value;
    return *this;
  }

  FPS& operator-=(const Mint& value) {
    if (this->empty()) this->resize(1, Mint(0));
    (*this)[0] -= value;
    return *this;
  }

  FPS& operator*=(const Mint& value) {
    const Mint scalar = value;
    for (Mint& coefficient : *this) coefficient *= scalar;
    return *this;
  }

  FPS& operator/=(const Mint& value) {
    assert(value != Mint(0));
    return *this *= value.inv();
  }

  FPS& operator*=(const FPS& rhs) {
    if (this->empty() || rhs.empty()) {
      this->clear();
      return *this;
    }
    const Base& lhs_base = *this;
    const Base& rhs_base = rhs;
    Base result = atcoder::convolution(lhs_base, rhs_base);
    this->assign(result.begin(), result.end());
    return *this;
  }

  FPS& operator/=(const FPS& rhs) {
    FPS divisor = rhs;
    divisor.shrink();
    assert(!divisor.empty());
    if (this->size() < divisor.size()) {
      this->clear();
      return *this;
    }
    const int quotient_degree = static_cast<int>(this->size() - divisor.size() + 1);
    FPS quotient = (rev().pre(quotient_degree) * divisor.rev().inv(quotient_degree))
                       .pre(quotient_degree)
                       .rev(quotient_degree);
    this->assign(quotient.begin(), quotient.end());
    return *this;
  }

  FPS& operator%=(const FPS& rhs) {
    FPS quotient = *this / rhs;
    *this -= quotient * rhs;
    shrink();
    return *this;
  }

  std::pair<FPS, FPS> div_mod(const FPS& rhs) const {
    FPS quotient = *this / rhs;
    FPS remainder = *this - quotient * rhs;
    remainder.shrink();
    return {std::move(quotient), std::move(remainder)};
  }

  FPS& operator*=(const Sparse& sparse) {
    if (this->empty() || sparse.empty()) {
      this->clear();
      return *this;
    }
    FPS result(this->size(), Mint(0));
    for (const auto& [degree, coefficient] : sparse) {
      assert(degree >= 0);
      if (degree >= static_cast<int>(this->size())) continue;
      for (int i = 0; i + degree < static_cast<int>(this->size()); ++i) {
        result[i + degree] += (*this)[i] * coefficient;
      }
    }
    *this = std::move(result);
    return *this;
  }

  FPS& operator/=(const Sparse& sparse) {
    assert(!sparse.empty());
    Sparse terms = sparse;
    std::sort(terms.begin(), terms.end(), [](const auto& a, const auto& b) {
      return a.first < b.first;
    });
    assert(terms.front().first >= 0);
    int first_nonconstant = 0;
    Mint constant = 0;
    while (first_nonconstant < static_cast<int>(terms.size()) &&
           terms[first_nonconstant].first == 0) {
      constant += terms[first_nonconstant++].second;
    }
    assert(constant != Mint(0));
    const Mint inverse_constant = constant.inv();
    for (int i = 0; i < static_cast<int>(this->size()); ++i) {
      Mint value = (*this)[i];
      for (int j = first_nonconstant; j < static_cast<int>(terms.size()) && terms[j].first <= i; ++j) {
        value -= (*this)[i - terms[j].first] * terms[j].second;
      }
      (*this)[i] = value * inverse_constant;
    }
    return *this;
  }

  FPS& operator<<=(int shift) {
    assert(shift >= 0);
    this->insert(this->begin(), shift, Mint(0));
    return *this;
  }

  FPS& operator>>=(int shift) {
    assert(shift >= 0);
    if (shift >= static_cast<int>(this->size())) this->clear();
    else this->erase(this->begin(), this->begin() + shift);
    return *this;
  }

  FPS operator-() const {
    FPS result(this->size());
    for (int i = 0; i < static_cast<int>(this->size()); ++i) result[i] = -(*this)[i];
    return result;
  }

  FPS operator+(const FPS& rhs) const { return FPS(*this) += rhs; }
  FPS operator-(const FPS& rhs) const { return FPS(*this) -= rhs; }
  FPS operator*(const FPS& rhs) const { return FPS(*this) *= rhs; }
  FPS operator/(const FPS& rhs) const { return FPS(*this) /= rhs; }
  FPS operator%(const FPS& rhs) const { return FPS(*this) %= rhs; }
  FPS operator+(const Mint& value) const { return FPS(*this) += value; }
  FPS operator-(const Mint& value) const { return FPS(*this) -= value; }
  FPS operator*(const Mint& value) const { return FPS(*this) *= value; }
  FPS operator/(const Mint& value) const { return FPS(*this) /= value; }
  FPS operator*(const Sparse& sparse) const { return FPS(*this) *= sparse; }
  FPS operator/(const Sparse& sparse) const { return FPS(*this) /= sparse; }
  FPS operator<<(int shift) const { return FPS(*this) <<= shift; }
  FPS operator>>(int shift) const { return FPS(*this) >>= shift; }

  FPS dot(const FPS& rhs) const {
    FPS result(std::min(this->size(), rhs.size()));
    for (int i = 0; i < static_cast<int>(result.size()); ++i) result[i] = (*this)[i] * rhs[i];
    return result;
  }

  Mint eval(Mint x) const {
    if (this->empty()) return Mint(0);
    if (this->size() == 1) return (*this)[0];
    if (this->size() < 8) {
      Mint result = 0;
      for (auto it = this->rbegin(); it != this->rend(); ++it) result = result * x + *it;
      return result;
    }
    Mint x2 = x * x, x4 = x2 * x2, a = 0, b = 0, c = 0, d = 0;
    std::size_t k = this->size(), r = k % 4;
    k -= r;
    if (r > 0) a = (*this)[k];
    if (r > 1) b = (*this)[k + 1];
    if (r > 2) c = (*this)[k + 2];
    while (k) {
      k -= 4;
      a = a * x4 + (*this)[k]; b = b * x4 + (*this)[k + 1];
      c = c * x4 + (*this)[k + 2]; d = d * x4 + (*this)[k + 3];
    }
    return ((d * x + c) * x + b) * x + a;
  }

  Mint operator()(Mint x) const { return eval(x); }

  void multiply(int degree, Mint coefficient) {
    assert(degree >= 0);
    if (degree == 0) {
      *this *= coefficient + Mint(1);
      return;
    }
    if (degree >= static_cast<int>(this->size())) return;
    for (int i = static_cast<int>(this->size()) - degree - 1; i >= 0; --i) {
      (*this)[i + degree] += (*this)[i] * coefficient;
    }
  }

  void divide(int degree, Mint coefficient) {
    assert(degree >= 0);
    if (degree == 0) {
      *this /= coefficient + Mint(1);
      return;
    }
    if (degree >= static_cast<int>(this->size())) return;
    for (int i = 0; i + degree < static_cast<int>(this->size()); ++i) {
      (*this)[i + degree] -= (*this)[i] * coefficient;
    }
  }

  FPS diff() const {
    if (this->size() <= 1) return {};
    FPS result(this->size() - 1);
    for (int i = 1; i < static_cast<int>(this->size()); ++i) {
      result[i - 1] = (*this)[i] * Mint(i);
    }
    return result;
  }

  FPS integral() const {
    assert(this->size() < static_cast<std::size_t>(Mint::mod()));
    FPS result(this->size() + 1);
    if (this->empty()) return result;
    result[1] = Mint(1);
    const int mod = Mint::mod();
    for (int i = 2; i <= static_cast<int>(this->size()); ++i)
      result[i] = -result[mod % i] * Mint(mod / i);
    for (int i = 1; i <= static_cast<int>(this->size()); ++i)
      result[i] *= (*this)[i - 1];
    return result;
  }

 private:
  static void inverse_step(FPS& error, const FPS& transformed, FPS& inverse, int next) {
    const int m = static_cast<int>(error.size());
    fps_detail::intt_raw(error);
    std::fill_n(error.begin(), m / 2, Mint(0));
    fps_detail::ntt(error);
    for (int i = 0; i < m; ++i) error[i] *= transformed[i];
    fps_detail::intt_raw(error);
    const Mint scale = Mint((Mint::mod() - 1) / m), factor = -scale * scale;
    for (int i = m / 2; i < next; ++i) inverse[i] = error[i] * factor;
  }

  static void extend_inverse(const FPS& source, FPS& inverse, FPS& transformed) {
    const int m = static_cast<int>(transformed.size());
    FPS error(m);
    for (int i = 0; i < m; ++i) error[i] = source[i] * transformed[i];
    inverse.resize(m);
    inverse_step(error, transformed, inverse, m);
    transformed.resize(2 * m);
    std::copy_n(inverse.begin(), m, transformed.begin());
    fps_detail::ntt(transformed);
  }

 public:
  FPS inv(int degree = -1) const {
    if (degree < 0) degree = static_cast<int>(this->size());
    if (degree <= 0) return {};
    FPS result(degree);
    result[0] = (*this)[0].inv();
    auto extend = [&](int first, int last) {
      for (int i = first; i < last; ++i) {
        Mint value = 0;
        const int count = std::min<int>(i + 1, this->size());
        for (int j = 1; j < count; ++j) value += (*this)[j] * result[i - j];
        result[i] = -value * result[0];
      }
    };
    const int start = this->size() <= 16 ? degree : std::min(degree, 64);
    extend(1, start);
    for (int length = start; length < degree; length <<= 1) {
      if (degree - length <= 16) {
        extend(length, degree);
        break;
      }
      const int size = length << 1, next = std::min(size, degree);
      FPS source(size), approximation(size);
      std::copy_n(this->begin(), std::min<int>(this->size(), next), source.begin());
      std::copy_n(result.begin(), length, approximation.begin());
      fps_detail::ntt(source);
      fps_detail::ntt(approximation);
      for (int i = 0; i < size; ++i) source[i] *= approximation[i];
      inverse_step(source, approximation, result, next);
    }
    return result;
  }

  FPS log(int degree = -1) const {
    if (degree < 0) degree = static_cast<int>(this->size());
    if (degree <= 0) return {};
    const int n = degree - 1, terms = std::min<int>(degree, this->size());
    if (n <= 64 || terms <= 64) {
      FPS q(n);
      for (int i = 0; i < n; ++i) {
        Mint x = i + 1 < terms ? (*this)[i + 1] * Mint(i + 1) : Mint(0);
        for (int j = 1; j < terms && j <= i; ++j) x -= (*this)[j] * q[i - j];
        q[i] = x;
      }
      return q.integral();
    }
    int m = 1;
    while (2 * m < n) m <<= 1;
    FPS g = inv(m), q(n), low(2 * m), f(2 * m);
    g.resize(2 * m);
    fps_detail::ntt(g);
    for (int i = 1; i <= m && i < terms; ++i) low[i - 1] = (*this)[i] * Mint(i);
    fps_detail::ntt(low);
    for (int i = 0; i < 2 * m; ++i) low[i] *= g[i];
    fps_detail::intt(low);
    std::copy_n(low.begin(), m, q.begin());
    std::fill(low.begin() + m, low.end(), Mint(0));
    std::copy_n(this->begin(), std::min(n, terms), f.begin());
    fps_detail::ntt(f);
    fps_detail::ntt(low);
    for (int i = 0; i < 2 * m; ++i) f[i] *= low[i];
    fps_detail::intt(f);
    for (int i = m; i < n; ++i)
      f[i - m] = (i + 1 < terms ? (*this)[i + 1] * Mint(i + 1) : Mint(0)) - f[i];
    std::fill(f.begin() + (n - m), f.end(), Mint(0));
    fps_detail::ntt(f);
    for (int i = 0; i < 2 * m; ++i) f[i] *= g[i];
    fps_detail::intt(f);
    std::copy_n(f.begin(), n - m, q.begin() + m);
    return q.integral();
  }

 private:
  template <class RootFunction>
  FPS sqrt_impl(RootFunction&& get_root, int degree) const {
    if (degree < 0) degree = static_cast<int>(this->size());
    if (degree <= 0) return {};
    int shift = 0;
    const int limit = std::min<int>(degree, this->size());
    while (shift < limit && (*this)[shift] == Mint(0)) ++shift;
    if (shift == limit) return FPS(degree);
    if (shift & 1) return {};
    const int half_shift = shift / 2, n = degree - half_shift;
    FPS f;
    if constexpr (std::is_same_v<RootFunction, std::nullptr_t>) {
      const auto root = fps_detail::mod_sqrt((*this)[shift]);
      if (!root) return {};
      f.resize(n);
      f[0] = *root;
      std::copy_n(this->begin() + shift + 1, std::min<int>(this->size() - shift, n) - 1, f.begin() + 1);
    } else {
      f.resize(n);
      std::copy_n(this->begin() + shift, std::min<int>(this->size() - shift, n), f.begin());
      f[0] = get_root(f[0]);
    }
    if (n == 1) return f;
    const Mint scale = (f[0] + f[0]).inv();
    for (int i = 1; i < std::min(n, 64); ++i) {
      Mint value = f[i];
      for (int j = 1; j < i; ++j) value -= f[j] * f[i - j];
      f[i] = value * scale;
    }
    const Mint inverse_two = Mint(2).inv();
    FPS inverse, transformed;
    if (n > 64) {
      inverse = f.inv(32);
      transformed = inverse.pre(64);
      fps_detail::ntt(transformed);
    }
    for (int m = 64; m < n; m <<= 1) {
      const int next = std::min(m * 2, n);
      FPS square(m * 2);
      std::copy_n(f.begin(), m, square.begin());
      fps_detail::ntt(square);

      extend_inverse(square, inverse, transformed);
      for (Mint& x : square) x *= x;
      fps_detail::intt(square);
      std::fill_n(square.begin(), m, Mint(0));
      for (int i = m; i < next; ++i) square[i] = f[i] - square[i];
      fps_detail::ntt(square);
      for (int i = 0; i < m * 2; ++i) square[i] *= transformed[i];
      fps_detail::intt(square);
      for (int i = m; i < next; ++i) f[i] = square[i] * inverse_two;
    }
    f <<= half_shift;
    return f;
  }

 public:
  FPS sqrt(int degree = -1) const {
    return sqrt_impl(nullptr, degree);
  }

  template <class RootFunction>
  FPS sqrt_with(RootFunction get_root, int degree = -1) const {
    return sqrt_impl(get_root, degree);
  }

  FPS exp(int degree = -1) const {
    if (degree < 0) degree = static_cast<int>(this->size());
    if (degree <= 0) return {};
    if (degree == 1) return FPS{Mint(1)};

    FPS inverse_numbers(degree), result(degree);
    inverse_numbers[1] = result[0] = Mint(1);
    const int mod = Mint::mod();
    for (int i = 2; i < degree; ++i)
      inverse_numbers[i] = -inverse_numbers[mod % i] * Mint(mod / i);

    const int initial = std::min(degree, 64);
    const int size = std::min<int>(degree, this->size());
    FPS derivative(initial);
    for (int i = 1; i < std::min(size, initial); ++i) derivative[i] = (*this)[i] * i;
    auto start = [&](FPS& a, int n, int sign) {
      for (int i = 1; i < n; ++i) {
        Mint sum = 0;
        for (int j = 1; j <= i; ++j) sum += derivative[j] * a[i - j];
        a[i] = sum * inverse_numbers[i] * sign;
      }
    };
    start(result, initial, 1);
    if (degree == initial) return result;
    FPS inverse_series(initial / 2);
    inverse_series[0] = Mint(1);
    start(inverse_series, initial / 2, -1);
    FPS inverse_transform = inverse_series.pre(initial);
    fps_detail::ntt(inverse_transform);

    for (int m = initial; m < degree; m <<= 1) {
      const int count = std::min(m, degree - m);
      const int z = count <= m / 2 ? m : 2 * m;
      const Mint scale = -Mint((mod - 1) / z);
      FPS transformed(z);
      std::copy_n(result.begin(), m, transformed.begin());
      fps_detail::ntt(transformed);
      if (z > m) extend_inverse(transformed, inverse_series, inverse_transform);

      FPS error(m);
      for (int i = 1; i < std::min(size, m); ++i) error[i] = (*this)[i] * i;
      fps_detail::ntt(error);
      for (int i = 0; i < m; ++i) error[i] *= transformed[i];
      fps_detail::intt_raw(error);
      for (int i = 0; i < count; ++i) error[i] = error[i] * inverse_numbers[m] - result[i] * i;
      error.resize(count);
      error.resize(z);
      fps_detail::ntt(error);
      for (int i = 0; i < z; ++i) error[i] *= inverse_transform[i];
      fps_detail::intt_raw(error);
      for (int i = 0; i < count; ++i) {
        error[i] *= scale * inverse_numbers[m + i];
        if (m + i < size) error[i] += (*this)[m + i];
      }
      std::fill(error.begin() + count, error.end(), Mint(0));
      fps_detail::ntt(error);
      if (z == m) {
        std::copy_n(result.begin(), count, transformed.begin());
        std::fill(transformed.begin() + count, transformed.end(), Mint(0));
        fps_detail::ntt(transformed);
      }
      for (int i = 0; i < z; ++i) error[i] *= transformed[i];
      fps_detail::intt_raw(error);
      for (int i = 0; i < count; ++i) result[m + i] = error[i] * scale;
    }
    return result;
  }

  FPS pow(std::int64_t exponent, int degree = -1) const {
    assert(exponent >= 0);
    if (degree < 0) degree = static_cast<int>(this->size());
    if (degree <= 0) return {};
    if (exponent == 0) {
      FPS result(degree, Mint(0));
      result[0] = Mint(1);
      return result;
    }
    int first = 0;
    while (first < static_cast<int>(this->size()) && (*this)[first] == Mint(0)) ++first;
    if (first == static_cast<int>(this->size())) return FPS(degree, Mint(0));
    const __int128 shift = static_cast<__int128>(first) * exponent;
    if (shift >= degree) return FPS(degree, Mint(0));
    const int shifted = static_cast<int>(shift);
    const int target = degree - shifted;
    const Mint leading = (*this)[first];
    FPS normalized = (*this >> first).pre(target);
    normalized *= leading.inv();
    FPS result = (normalized.log(target) * Mint(exponent)).exp(target);
    result *= leading.pow(exponent);
    result <<= shifted;
    result.resize(degree, Mint(0));
    return result;
  }

  FPS mod_pow(std::int64_t exponent, const FPS& modulus) const {
    assert(exponent >= 0 && !modulus.empty());
    FPS base = *this % modulus;
    FPS result = FPS{Mint(1)} % modulus;
    while (exponent > 0) {
      if (exponent & 1) result = (result * base) % modulus;
      exponent >>= 1;
      if (exponent) base = (base * base) % modulus;
    }
    return result;
  }
};

template <class Mint>
using FPS = FormalPowerSeries<Mint>;

}
