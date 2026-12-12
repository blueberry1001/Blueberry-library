---
title: Multipoint Evaluation
documentation_of: //blueberry/math/multipoint-evaluation.hpp
---

[カテゴリへ戻る]({{ '/categories/math.html' | relative_url }})

## 概要

多項式の値を任意の点でまとめて求めます。係数は次数昇順で、Mintは素数modulusのACL `static_modint` を使います。中間計算に必要なNTT長をmodulusがサポートすることが前提です。

N=f.size()、M=x.size()、K=N+M+1として、最悪時間O(K log² K)、追加メモリO(N+M log(M+1))です。
係数列が空または係数が1個のときはO(M)時間です。N, M がともに正で、係数が128個以下または評価点が32個以下なら各係数について全点をまとめてHorner法で評価し、時間はO(NM)、追加メモリは返り値を含めてO(M)です。
評価点が1個の場合は係数数にかかわらずO(N)時間、O(1)メモリです。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`multipoint_evaluation`](#evaluate) | O(K log² K) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 大きな入力には積木を使い、各節点で多項式を割る代わりに、兄弟の積多項式との中間積を子に渡します。末尾の零係数は評価前に読み飛ばします。
- 直接評価を使わない場合、末尾の零を除いた係数数が点数の4倍以上で、直前の2冪からの超過が1〜M個なら、その個数 $b$ だけ低次の項を分けます。同じ積木で $f(X)=X^b g(X)+h(X)$ の $g,h$ をそれぞれ評価して合成します。高次側の係数数が2冪になるため、根で使う最大変換長を半減できます。
- 節点の積多項式を $Q(X)=\prod_i(X-x_i)$ とします。長さ $N$ の係数を逆順にした $F$ と、次数 $d$ の $Q$ の係数を逆順にした $R$ を使い、節点の状態を $a_j=[X^{N-1-j}]F/R$（$0\le j<d$、負の次数は零）と定めます。根では既存FPSで $R$ の逆数を求めます。
- 子の兄弟の積を $S$、その次数を $s$ とすると、子の状態は $a(X)S(X)$ の $s$ 次から $d-1$ 次です。長さ $\mathrm{bit\_ceil}(d)$ の循環畳み込みでも、折り返しは $s$ 次未満にしか届きません。積木の構築時に保存したACLのNTT結果を再利用します。
- 積木自体の構築では、$d$ が2冪のときに最高次係数の1だけが定数項に折り返すので補正します。16点以下では $Q/(X-x_i)$ の係数を合成除法で高次から順に求め、状態との内積で各点の値を得ます。
- `N,M < mod` かつ `4*bit_ceil(K)` 以下の2冪変換長をmodulusがサポートする範囲を十分条件とします。998244353を想定します。
- サイズ・内部添字はintに収まる必要があります。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/multipoint-evaluation.hpp"
int main() {
  using mint = atcoder::modint998244353;
  std::vector<mint> f{1, 2, 3}, x{0, 1, 2, 1};
  auto y = blueberry::multipoint_evaluation(f, x);
  assert((y == std::vector<mint>{1, 6, 17, 6}));
}
```
{% endraw %}

<details class="api-operation" id="evaluate" markdown="1">
<summary><code>vector&lt;Mint&gt; multipoint_evaluation(f, x)</code> — 最悪 O(K log² K)</summary>

返り値の `i` 番目は `f(x[i])`。点の順序を保持し、重複点も許します。
空の係数列は零多項式、空の点列は空の結果です。末尾の零係数も許します。

{% raw %}
```cpp
std::vector<mint> zero;
auto y = blueberry::multipoint_evaluation(zero, std::vector<mint>{5});
assert(y[0] == mint(0));
```
{% endraw %}

注意点: 入力を変更せず、返り値は独立した所有値です。参照失効はありません。
modint内で演算するため係数の整数オーバーフローはありません。計算量は償却ではなく最悪値です。
`polynomial_detail` は内部実装であり公開APIではありません。
係数が0個または1個ならO(M)、N, M がともに正で係数が128個以下または点が32個以下ならO(NM)時間、返り値を含む追加メモリはO(M)です。
評価点が1個ならO(N)時間、O(1)メモリです。
小さい係数列に対しても、上記のmodulus・NTT長の前提は変わりません。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証・性能</summary>

## 出典・検証 {#出典検証}

- [Library Checker](https://judge.yosupo.jp/problem/multipoint_evaluation) に対応。
  [Nyaan](https://nyaannyaan.github.io/library/fps/multipoint-evaluation.hpp.html) の小次数で直接評価する設計と
  [Luzhiled](https://ei1333.github.io/library/math/fps/multipoint-evaluation.hpp.html) の剰余木を調査し、数式から独立に実装しました。
  外部コードの転記はありません。固定seedのHorner法比較は `tests/random/multipoint-low-degree.cpp` などで実施します。
  候補比較と測定条件は [追加時の調査](https://github.com/blueberry1001/Blueberry-library/blob/main/docs/development/math-batch-four.md) を参照してください。

</details>
