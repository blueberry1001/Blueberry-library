---
title: Count Subsequences
documentation_of: //blueberry/string/count-subsequences.hpp
---

[カテゴリへ戻る]({{ '/categories/string.html' | relative_url }})

## 概要

数列や文字列の、空でない相異なる部分列を数えます。同じ値の並びは一度だけ数えます。記号の `<` は狭義弱順序を満たし、順序で同値な記号を同一視します。Countには正確な加算・減算が必要です。

入力長N、異なる記号数Kとして、一般には時間O(N log(N+1))、追加メモリO(N+K)です。小さい整数値域では、値域の幅Wに対して時間O(N+W)、追加メモリO(W)の経路も使います。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`Count`](#count) | O(N log(N+1)) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- ACLにはない数え上げDPで、直前の同じ記号による重複を差し引きます。
- 一般の記号は添字をソートして座標圧縮するので、記号自体のコピーやハッシュは不要です。8bit環境の1バイト整数型は、Nが64以上でCountが1024バイト以下ならunsigned charへ変換し、256要素の表を直接参照します。
- それより広い標準整数型はNが256以上なら値域の幅W（最大値−最小値+1）を調べます。
  Countがtrivially copyableかつ `sizeof(Count) <= sizeof(std::size_t)` の場合、Wが2N以下なら
  値域の表を直接参照します（配列1本の要素数上限の範囲内）。表は最大で座標圧縮の添字配列2本分です。
  それ以外のCountではWが65536以下・N/2+1以下・262144/sizeof(Count)+1以下の場合に限ります。
- 値域の判定では先に少数の要素を調べ、候補に残った場合だけ全体の最小値と最大値を確認します。
  符号付き端点もunsignedに変換して差を取り、幅の上限を超えた場合はソートに戻ります。
- Sequenceは `size()` と定数時間の `operator[]` を持つ型です。比較とCountの演算を定数時間として計算量を示します。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <string>
#include <vector>
#include <atcoder/modint>
#include "blueberry/string/count-subsequences.hpp"
int main() {
  using Mint = atcoder::modint998244353;
  assert(blueberry::count_subsequences<Mint>(std::string("aba")).val() == 6);
  assert(blueberry::count_subsequences<Mint>(std::string{}).val() == 0);
  std::vector<int> a(256, -128);
  a.back() = 127;
  assert(blueberry::count_subsequences<Mint>(a).val() == 511);
  a.back() = 383;
  assert(blueberry::count_subsequences<Mint>(a).val() == 511);
}
```
{% endraw %}

<details class="api-operation" id="count" markdown="1">
<summary><code>Count count_subsequences&lt;Count&gt;(const Sequence&amp; sequence)</code> — O(N log(N+1))</summary>

入力の空でない相異なる部分列数を返します。空入力は0、同じ記号のみN個ならNです。
Countは0と1から構築でき、コピー代入、加算、減算が正確に行える型を指定します。
体や除算は不要なので、合成数法のmodintも使えます。

{% raw %}
```cpp
std::vector<int> a{2, 2, 2};
auto answer = blueberry::count_subsequences<long long>(a); // 3
```
{% endraw %}

注意点: 整数Countでは答えだけでなく中間値 `total + total` も表現範囲内である必要があります。
浮動小数点による近似は想定しません。通常はACLのmodintを使ってください。
入力を変更せず、参照も保持しません。戻り値は独立した値です。計算量は最悪時間で、償却ではありません。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証・性能</summary>

## 出典・検証 {#出典検証}

- [Library Checker公式解法](https://github.com/yosupo06/library-checker-problems/blob/master/enumerative_combinatorics/number_of_subsequences/sol/correct.cpp) と [maspypyの数え上げDP](https://github.com/maspypy/library/blob/main/string/count_subsequence.hpp) の状態定義を調査し、座標圧縮と配列を使って独立に実装しました。
- [Number of Subsequences](https://judge.yosupo.jp/problem/number_of_subsequences) の専用verify、全部分集合からの重複除去を使うランダム比較、空・同一値・負値・小さい法で検証します。
- 比較測定の入力生成・候補実装は [benchmark/batch-three-subsequences.cpp](https://github.com/blueberry1001/Blueberry-library/blob/main/benchmark/batch-three-subsequences.cpp)、生ログは同ディレクトリの `batch-three-subsequences.log` に保存します。
- GCC 13.3 / gnu++20 / -O2 / N=500000、同一入力5回の中央値は、8記号で配列圧縮12.44ms・map 6.67ms、500000種類を生成範囲とする入力で47.18ms・184.81msでした。小アルファベットではmapが有利ですが、大きな入力での局所性とノード単位allocationの回避を優先して配列圧縮を採用しました。測定時の共有WSL環境の負荷も含むため、異環境への速度比は主張しません。

</details>
