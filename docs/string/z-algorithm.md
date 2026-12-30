---
title: Z Algorithm
documentation_of: //blueberry/string/z-algorithm.hpp
---

[カテゴリへ戻る]({{ '/categories/string.html' | relative_url }}) · [共通ガイド]({{ '/guide.html' | relative_url }})

## 概要

本文の各位置から、指定した列の先頭と何文字一致するかを求めます。
本文自身と比べるなら `z_algorithm`、別のパターンと比べるなら `z_match` を使います。

本文の長さをN、パターンの長さをMとします。返り値は長さNの `vector<int>` です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`z_algorithm`](#z-algorithm) | O(N) |
| [`z_match(text, pattern)`](#z-match) | O(N) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- Sequenceは `size()` と整数添字アクセスを持つ列です。`0 <= N <= INT_MAX` を仮定し、
  各アクセスと同値関係を表す `==` をO(1)として計算量を示します。
- `z_match` ではパターンも同じ条件を満たし、`0 <= M <= INT_MAX` とします。NとMの和に制限はありません。
  本文とパターンの型は異なっても構いません。`pattern[j] == pattern[k]` と `pattern[j] == text[i]`
  が同じ同値関係に従う必要があります。いずれも入力を変更せず、戻り値は入力への参照を保持しません。
- 結果を含むメモリはO(N)です。結果を除く作業領域は `z_algorithm` がO(1)、`z_match` がO(min(N,M))です。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <string>
#include "blueberry/string/z-algorithm.hpp"
int main() {
  const std::string s = "ababa";
  auto z = blueberry::z_algorithm(s);
  assert(z == std::vector<int>({5, 0, 3, 0, 1}));
  assert(blueberry::z_algorithm(std::string{}).empty());
  assert((blueberry::z_algorithm(std::vector<int>{2, 1, 2, 1, 2, 1}) == std::vector<int>{6, 0, 4, 0, 2, 0}));
  assert(blueberry::z_match(s, std::string("aba")) == std::vector<int>({3, 0, 3, 0, 1}));
  assert(blueberry::z_match(s, std::string{}) == std::vector<int>(5, 0));
  assert(blueberry::z_match(std::string{}, s).empty());
  const std::vector<short> p{2, 2};
  assert(blueberry::z_match(std::vector<int>{2, 2, 2}, p) == std::vector<int>({2, 2, 1}));
}
```
{% endraw %}

<details class="api-operation" id="z-algorithm" markdown="1">
<summary><code>vector&lt;int&gt; z_algorithm(sequence)</code> — O(N)</summary>

`result[i]` は `sequence[i..]` と `sequence[0..]` の最長共通接頭辞長です。`result[0]` は列全体の長さです。

{% raw %}
```cpp
auto z = blueberry::z_algorithm(std::string("aabaaab"));
int match = z[3];
```
{% endraw %}

先頭要素が一致しない位置は初期値の0を使います。末尾に届かない長さLの一致区間で、
先頭からのずれjに対して `z[j]` と `L-j` の小さい方を使えます。
前者が短ければ区間内の不一致、長ければ区間の直後の不一致で長さが決まります。
両者が等しいときだけ区間の外を比較します。

位置iから末尾まで一致すればiは周期です。先頭i個の値から `z[i+j] = min(z[j], N-i-j)`
で次の最大i個を埋め、2iも周期なので確定済みの範囲を倍々に広げます。

注意点: 空列の返り値は空vectorです。要素比較が副作用を持たず、列が計算中に変更されないようにしてください。

</details>

<details class="api-operation" id="z-match" markdown="1">
<summary><code>vector&lt;int&gt; z_match(text, pattern)</code> — O(N)</summary>

`result[i]` は `text[i..]` と `pattern` の最長共通接頭辞長です。
空でないパターンなら値がMの位置が一致の開始位置で、重なる出現も検出できます。
ACLの `z_algorithm` などで連結して求める場合の区切り文字や、パターン長での切り詰めは不要です。

{% raw %}
```cpp
const std::string text = "ababaab", pattern = "aba";
auto len = blueberry::z_match(text, pattern);
int pieces = 0, i = 0, end = 0;
while (end < static_cast<int>(text.size())) {
  int prev = end;
  for (; i <= prev; ++i) end = std::max(end, i + len[i]);
  if (end == prev) { pieces = -1; break; }
  ++pieces;
}
assert(pieces == 3);
```
{% endraw %}

[ABC257 G](https://atcoder.jp/contests/abc257/tasks/abc257_g) のように、パターンの空でない接頭辞を
何個つなげれば本文を作れるかを求める例です。位置iから長さ1〜`len[i]` のすべてを選べるので、
使用個数の上限を1増やすたび、到達可能な区間の右端を更新できます。各位置は1回だけ調べます。

照合では一致長Lが既存のパターン側Z配列の長さを超えたときだけ、パターンの先頭から
`min(2L, M, N)` 要素のZ配列を構築します。Lが1以下なら不要です。
構築長は上限に達するまで倍以上に増えるので、合計O(min(N,M))です。
一致区間内の値は `z_algorithm` と同様に決まり、本文を直接比較する範囲の右端は後退しません。
パターン全体が同じ文字の繰り返しなら、完全一致の直後に同じ文字が続く間は1文字ずつずらしても完全一致します。

注意点: 本文が空なら空vector、パターンが空ならN個の0を返します。末尾の空の接尾辞は含みません。
パターンの一部に任意の文字と一致する記号を使うと、同値関係の前提を満たさない場合があります。

</details>
