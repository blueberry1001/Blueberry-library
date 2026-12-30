---
title: Subset Convolution
documentation_of: //blueberry/math/subset-convolution.hpp
---

[カテゴリへ戻る]({{ '/categories/math.html' | relative_url }})

## 概要

`c[S] = Σ_{A⊆S} a[A] b[S\A]` を計算する部分集合畳み込みです。添字は集合のbit maskで、AND/OR畳み込みと異なり、積に使う二集合は互いに素です。入力は同長N、N=0またはN=2^Kで、Tは可換環を要求します。除算が不要なため、整数型、ACL modint、標数2の体でも使えます。

最悪時間O(N(1+K)²)、追加メモリO(N(1+K)+1)です。空同士は空、N=1は要素積を返します。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`subset_convolution`](#convolution) | O(N(1+K)²) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 集合の要素数ごとのzeta変換（ranked transform）を使います。ACLの通常の多項式convolutionは再実装しません。自動パディングはしません。
- `T{}` はゼロ、Tはコピー・`+=`・`-=`・`*` を持つ型です。係数演算・コピーをO(1)とします。中間値を含む全演算のオーバーフローを呼出側で防いでください。
- `N<=128` でconst参照の係数同士を乗算・加算できる場合は部分集合を直接列挙し、O(3^K)時間・O(N)領域で計算します。それ以外は長さ `N(K+1)` の係数配列2本と、各maskの要素数を記録するNバイトの表を使います。
- 各maskの初期化や積の計算が済むたびに、そのmaskで終わる長さ2, 4, 8, …のブロックを短い順に合成します。各長さで先頭添字が長さの倍数のブロックだけを処理します。zeta変換では、ブロック内で固定された上位ビットの1の個数より低い次数を省きます。
- 要素数rの集合は逆変換で自分自身と上位集合にしか寄与しないので、係数積は次数 `min(K, 2r)` からrまで降順に上書きします。逆変換で1ビット追加した後、さらに追加できるビット数は `K - popcount(ブロック末尾のmask)` です。したがって次数 `r + 1 + K - popcount(ブロック末尾のmask)` を超える項も省けます。
- 入力はconst参照で変更せず、返り値は独立したvectorです。内部参照や格納領域を公開しません。
- N(K+1)がsize_tに収まり、vectorが確保可能なサイズであることが前提です。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include <atcoder/modint>
#include "blueberry/math/subset-convolution.hpp"
int main() {
  using Mint = atcoder::modint998244353;
  std::vector<Mint> a{1, 2, 3, 4}, b{5, 6, 7, 8};
  auto c = blueberry::subset_convolution(a, b);
  assert(c[0] == 5 && c[3] == 60);
  assert(a[0] == 1 && b[0] == 5);
  assert(blueberry::subset_convolution<Mint>({}, {}).empty());
}
```
{% endraw %}

<details class="api-operation" id="convolution" markdown="1">
<summary><code>vector&lt;T&gt; subset_convolution(const vector&lt;T&gt;&amp; a, const vector&lt;T&gt;&amp; b)</code> — O(N(1+K)²)</summary>

集合 S の各分割 A と S\A に対する積の和を、全 mask 分まとめて返します。

{% raw %}
```cpp
auto c = blueberry::subset_convolution(a, b);
```
{% endraw %}

注意点: a.size()==b.size()、空または2冪長が必要。重なりを許す OR 畳み込みではありません。入力を破壊しません。
</details>

<details class="library-notes" markdown="1">
<summary>出典・検証・性能</summary>

## 出典・検証 {#出典検証}

- [Björklund, Husfeldt, Kaski, Koivisto: Fourier meets Möbius (2006)](https://arxiv.org/abs/cs/0611101): ranked zeta/Möbius による O(K²2^K) 部分集合畳み込みの原論文。
- [Library Checker Subset Convolution](https://judge.yosupo.jp/problem/subset_convolution): `verify/math/subset-convolution.test.cpp`。
- [Fastest 352953](https://judge.yosupo.jp/submission/352953)、[339759](https://judge.yosupo.jp/submission/339759): SIMD と専用剰余演算を用いる実装を調査。命令セット依存の公開コードは転記せず、連続配列の汎用実装を採用しました。公開実行時間とローカル時間は直接比較しません。
- `tests/random/algebra-expansion.cpp`: 全分割の愚直解、空・長さ1、標数2、乗算の左右で結果が異なる上三角行列を検証。

</details>
