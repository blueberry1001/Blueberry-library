---
title: Linear Recurrence
documentation_of: //blueberry/math/linear-recurrence.hpp
---

[カテゴリへ戻る]({{ '/categories/math.html' | relative_url }}) · [共通ガイド]({{ '/guide.html' | relative_url }})

## 概要

有限の数列から最小次数の線形漸化式を求めるBerlekamp–Masseyと、与えた漸化式のk番目を求めるBostan–Moriです。添字は0から始まり、係数順は `a[i] = c[0]*a[i-1] + ... + c[d-1]*a[i-d]` です。BMには厳密な体、k項目の計算には素数modulusのACL `static_modint` が必要です。NTT に対応しない法や変換長でも直接計算に切り替わるため、法 1000000007 でも使えます。

入力長NのBMはO(N²)時間・追加メモリO(N)です。次数dのk項目は、O(M(d) log(k+1))時間・追加メモリO(d)です。必要な長さの NTT が使えれば M(d)=O(d log(d+1))、それ以外では M(d)=O(d²) です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`berlekamp_massey`](#berlekamp-massey) | O(N²) |
| [`linear_recurrence_kth`](#kth) | O(M(d) log(k+1))、k&lt;dはO(1) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- ACLのmodintと畳み込みを利用し、ACLにない級数の係数抽出・漸化式推定を実装しています。
- BMの係数型には加減乗除・零比較が必要です。ACLの素数modintを推奨します。
- `k >= d > 0` で `bit_ceil(2*d+1)` が `Mint::mod()-1` を割り切るとき、必要な NTT 長に対応します。`modint998244353` では `d <= 4,194,303` です。この条件を満たさない場合は全段で直接計算するため、大きな次数には不向きです。
- `k < d` は初期値を O(1) で返します。
- Bostan–Moriの各段で分子・分母に `Q(−x)` を掛け、分子は `k` と同じ偶奇、分母は偶数次を残します。次に必要な次数は高々 `floor(k/2)` です。
- 初期の分子は初期値多項式と分母の積を次数 $d$ 未満に切ったものです。短い場合と NTT が使えない場合は必要な係数だけを直接求めます。
- 各段の分母の長さが52以下、または必要な NTT 長に非対応のときは、残す偶奇に限って直接積を計算します。分母では同じ偶奇の $i,j$ の組しか使わず、$i \ne j$ とその逆の寄与は等しいので一度だけ計算して2倍します。標数2では交差項が消えます。
- NTT を使う場合はACL内部の `butterfly` のビット反転順で隣り合う評価点 `x, −x` を使います。`Q(x)Q(−x)` は偶関数なので半分の長さで逆変換し、未正規化の分子と倍率を揃えるために2倍します。
- すべての入力vectorは変更せず、返却値がデータを所有します。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/linear-recurrence.hpp"
int main() {
  using mint = atcoder::modint998244353;
  std::vector<mint> prefix{0, 1, 1, 2, 3, 5, 8, 13};
  auto coefficients = blueberry::berlekamp_massey(prefix);
  assert((coefficients == std::vector<mint>{1, 1}));
  std::vector<mint> initial{0, 1};
  assert(blueberry::linear_recurrence_kth(initial, coefficients, 10) == mint(55));
  assert(blueberry::berlekamp_massey(std::vector<mint>{}).empty());
}
```
{% endraw %}

<details class="api-operation" id="berlekamp-massey" markdown="1">
<summary><code>vector&lt;Mint&gt; berlekamp_massey(sequence)</code> — O(N²)</summary>

`sequence[d..N)` に適合する最小次数 $d$ の漸化式を返します。複数の最短解がある場合は1つを返します。
空列・全0列の結果は空です。先頭に1を付けた消去多項式ではなく、上記の漸化式係数を返します。

{% raw %}
```cpp
using mint = atcoder::modint998244353;
auto c = blueberry::berlekamp_massey(std::vector<mint>{2, 6, 18, 54});
assert((c == std::vector<mint>{3}));
```
{% endraw %}

注意点: 有限prefixに適合する式を求めるだけで、未観測の項を保証するものではありません。
真の次数が $d$ 以下と分かる列の復元には通常 $2d$ 項以上を与えます。
`sequence.size() < INT_MAX` が前提です。係数型は厳密な体で、`Mint(1) / x` を含む四則演算と零比較が必要です。浮動小数の近似比較や合成数modintは対象外です。
末尾0を含む係数も次数に意味があるため、勝手に削除しないでください。次数を更新するときだけ逆元の計算と係数vectorのコピーを行います。

</details>

<details class="api-operation" id="kth" markdown="1">
<summary><code>Mint linear_recurrence_kth(initial, coefficients, uint64_t k)</code> — O(M(d) log(k+1))</summary>

`initial.size() == coefficients.size() == d` が前提です。最初の $d$ 項を初期値、
$i\ge d$ に上記の漸化式を適用した列の $a_k$ を返します。
両vectorが空なら0、`k < d` なら初期値を返します。`k` はuint64全域を扱います。

{% raw %}
```cpp
using mint = atcoder::modint998244353;
std::vector<mint> initial{3, 9, 7}, coefficients{1, 0, 0};
assert(blueberry::linear_recurrence_kth(initial, coefficients, 1'000'000'000'000ULL) == mint(7));
```
{% endraw %}

注意点: 長さ不一致はassertの対象です。末尾係数0でも初期値を省略できません。
`k >= d > 0` では `d < INT_MAX/2` が前提で、assertでも検査します。
法 1000000007 などでの直接計算には変換長の制約がありません。
`Mint` がdynamic_modintの場合はコンパイルできません。負のindexはunsigned変換されるので渡さないでください。

</details>

<details class="library-notes" markdown="1">
<summary>応用例　有向グラフの長さ K の歩道数</summary>

[Educational DP Contest R – Walk](https://atcoder.jp/contests/dp/tasks/dp_r) で求めるのは、長さ $K$ の歩道の全始点・終点にわたる合計です。隣接行列を $A$、全要素が1の列ベクトルを $u$ とすると、答えは $s_K=u^T A^K u$ です。$N$ 頂点のとき、Cayley–Hamilton の定理から $s_t$ は次数 $N$ 以下の線形漸化式に従います。法 1000000007 は素数なので、$s_0$ から $2N$ 項を求めれば BM で復元できます。実際、得られた次数 $d \le N$ の漸化式の誤差列も $s_t$ のシフトの線形結合なので、同じ特性多項式による漸化式を満たします。先頭 $2N-d \ge N$ 個の誤差が0であることから、以降の誤差もすべて0です。

{% raw %}
```cpp
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/linear-recurrence.hpp"
int main() {
  using M = atcoder::modint1000000007;
  int n;
  std::uint64_t k;
  std::cin >> n >> k;
  std::vector<std::vector<int>> edges(n);
  for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
    int a;
    std::cin >> a;
    if (a) edges[i].push_back(j);
  }
  std::vector<M> s(std::min<std::uint64_t>(2 * n, k + 1)), v(n, 1);
  s[0] = n;
  for (std::size_t t = 1; t < s.size(); ++t) {
    std::vector<M> next(n);
    for (int i = 0; i < n; ++i) {
      for (int j : edges[i]) next[i] += v[j];
      s[t] += next[i];
    }
    v.swap(next);
  }
  if (k >= s.size()) {
    auto c = blueberry::berlekamp_massey(s);
    s.resize(c.size());
    std::cout << blueberry::linear_recurrence_kth(s, c, k).val() << '\n';
  } else {
    std::cout << s[k].val() << '\n';
  }
}
```
{% endraw %}

$1 \le N \le 50$、$1 \le K \le 10^{18}$、辺の重みは1です。辺数を $E$、復元した次数を $d$ とすると、時間は $O(N^2 + NE + d^2 \log(K+1))$、入力を含む空間は $O(N+E)$ です。$K<2N$ なら直接 DP で止めます。各頂点対の答えが必要な場合にはこの合計だけでは足りません。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証・性能</summary>

## 出典・検証 {#出典検証}

- [emthrmのBM](https://github.com/emthrm/cp-library/blob/master/include/emthrm/math/formal_power_series/berlekamp-massey.hpp)、
  [NyaanのBM](https://github.com/NyaanNyaan/library/blob/master/fps/berlekamp-massey.hpp)、
  [Bostan–Mori](https://github.com/emthrm/cp-library/blob/master/include/emthrm/math/formal_power_series/bostan-mori.hpp) を調査し、
  係数の順序・符号を統一して独立実装しました。外部コードは転記していません。
  Fastestのhalf-GCDによる高速BMや専用SIMD NTTは、実装規模と移植性を考えて今回採用していません。

- 公式問題: [Find Linear Recurrence](https://judge.yosupo.jp/problem/find_linear_recurrence)、
  [Kth term](https://judge.yosupo.jp/problem/kth_term_of_linearly_recurrent_sequence)。
  法 1000000007 の歩道数の例では行列累乗と直接 DP でも照合します。測定条件と全試行はリポジトリの `benchmark/results/perf_20261212_walk/` にあります。
  追加テストはGaussian eliminationで最小次数を確認し、直接DP・独立したKitamasa法でk項目を照合します。

</details>
