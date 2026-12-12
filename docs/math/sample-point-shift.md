---
title: Sample Point Shift
documentation_of: //blueberry/math/sample-point-shift.hpp
---

[カテゴリへ戻る]({{ '/categories/math.html' | relative_url }})

## 概要

次数N未満の多項式のy[i]=f(i)から、f(start),...,f(start+count-1)を求めます。Mintは素数modulusのACL `static_modint` を使い、必要なNTT長をmodulusがサポートすることが前提です。

N=y.size()、M=count、K=N+M+1として、最悪時間O(K log K+log mod)、追加メモリO(K)です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`sample_point_shift`](#shift) | O(K log K+log mod) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- `0 <= N,M < mod`、`2*N+M` が `int` に収まり、`bit_ceil(2*N+M)` のNTT長をサポートすることが前提です。998244353を想定します。
- 既知の標本点では値を直接コピーします。全点が既知の場合と `N <= 1` の場合は O(M+1) 時間です。
- 未知の点は法をまたがない区間に分けて補間します。区間長を L とし、`min(N,L) <= 60` なら必要な L 個の内積だけを求めます。
- それ以外では ACL 内部の `butterfly` と `butterfly_inv` を使い、長さ N と D=N+L−1 の列を長さ `bit_ceil(D)` で循環畳み込みします。通常の積の最高次数は N+D−2 なので、折り返しは N−2 次以下に限られます。使うのは N−1 次から D−1 次までの L 項です。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/sample-point-shift.hpp"
int main() {
  using mint = atcoder::modint998244353;
  std::vector<mint> y{0, 1, 4};
  auto shifted = blueberry::sample_point_shift(y, mint(3), 3);
  assert((shifted == std::vector<mint>{9, 16, 25}));
}
```
{% endraw %}

<details class="api-operation" id="shift" markdown="1">
<summary><code>vector&lt;Mint&gt; sample_point_shift(y, start, count)</code> — O(K log K+log mod)</summary>

ちょうど `count` 個の値を返します。開始点が既存の標本点と重なる場合も、modulusを跨ぐ場合も有効です。
空入力は零多項式とみなし、`count` 個の零を返します。`count==0` は空の結果です。

{% raw %}
```cpp
auto shifted = blueberry::sample_point_shift(std::vector<mint>{0, 1, 4}, mint(-1), 3);
assert((shifted == std::vector<mint>{1, 0, 1}));
```
{% endraw %}

注意点: 連続点の値を渡します。係数列を渡す操作ではありません。
入力は変更せず、返り値は独立した所有値です。参照失効はありません。
係数演算はmodintで行い整数オーバーフローを避けます。サイズ上限は上記の前提に従ってください。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証・性能</summary>

## 出典・検証 {#出典検証}

- [Library Checker](https://judge.yosupo.jp/problem/shift_of_sampling_points_of_polynomial) に対応。
  [Luzhiled](https://ei1333.github.io/library/math/combinatorics/sample-point-shift.hpp) のLagrange重みと畳み込み、
  [Nyaan](https://nyaannyaan.github.io/library/fps/multipoint-evaluation.hpp.html) の一般点評価を候補として調査しました。
  数式から独立に実装しコードの転記はありません。Horner法、既存点との重複、modulus跨ぎをランダム比較します。
  [追加時の調査](https://github.com/blueberry1001/Blueberry-library/blob/main/docs/development/math-batch-four.md) に測定条件を記載します。

</details>
