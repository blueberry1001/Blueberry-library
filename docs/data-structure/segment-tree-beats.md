---
title: Segment Tree Beats
documentation_of: //blueberry/data-structure/segment-tree-beats.hpp
---

[カテゴリへ戻る]({{ '/categories/data-structure.html' | relative_url }})

## 概要

区間の上限制限・下限制限・加算と、和・最小値・最大値を扱います。公開型はlong longで、構築値・set/chmin/chmaxの引数・各更新後の要素は **−2^60 < x < 2^60** に収めてください。

Nは配列長、Qは更新・問合せ総数。構築・メモリはO(N)、chmin/chmaxの混合更新列全体はO((N+Q)log²(N+1))、更新1回の最悪はO(N)です。add/set/get/prod/min/maxは最悪O(log(N+1))、all_prod/sizeはO(1)。添字は0始まり、区間は `[l,r)` です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`SegmentTreeBeats`](#construct) | O(N) |
| [`tree.size`](#size) | O(1) |
| [`tree.chmin`](#chmin) | 償却 O(log²(N+1)) |
| [`tree.chmax`](#chmax) | 償却 O(log²(N+1)) |
| [`tree.add`](#add) | O(log(N+1)) |
| [`tree.prod`](#prod) | O(log(N+1)) |
| [`tree.min`](#min) | O(log(N+1)) |
| [`tree.max`](#max) | O(log(N+1)) |
| [`tree.all_prod`](#all-prod) | O(1) |
| [`tree.get`](#get) | O(log(N+1)) |
| [`tree.set`](#set) | O(log(N+1)) |

<details class="extra-operations" markdown="1">
<summary>その他の操作・型</summary>

| 操作 | 計算量 |
| --- | --- |
| [`SegmentTreeBeats`（コピー構築）](#copy-construct) | O(N) |
| [`operator=`（コピー代入）](#copy-assign) | O(N + Ndst) |
| [`SegmentTreeBeats`（移動構築）](#move-construct) | O(1) |
| [`operator=`（移動代入）](#move-assign) | O(Ndst) |
| [`~SegmentTreeBeats`](#destruct) | O(N) |

</details>

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- `blueberry::SegmentTreeBeats` は、単純な遅延作用にできないchmin/chmaxを最大・第2最大・最小・第2最小で処理します。ACLの通常のlazy_segtreeとは対象が異なります。
- `0 <= N <= INT_MAX/4`。addの引数はlong longで、更新後の全要素が上記範囲に収まる必要があります。prod/all_prodで返す和もlong longに収めてください。空の和は0、空の最小・最大はnulloptです。
- 区間和は GNU 拡張の符号付き 128bit で保持し、個数との積もこの幅で計算します。全要素が等しい区間は子をその値で上書きでき、過去の加算を保持しません。
- $B=2^{60}$ とします。非一様な区間で、最後に子と同期した時点（構築・pull・pushの直後）の最小・最大を $m,M$、以降の遅延加算を $d$ とすると、区間が非一様な間は最小値が $m+d$ 以上、最大値が $M+d$ 以下です。各要素の制約より $|d|<2B$ です。伝播途中の子の極値と第2極値は絶対値が $3B$ 未満、加算の合成と極値の補正量は絶対値が $4B$ 未満なので符号付き 64bit に収まります。第2極値がないことを示す番兵 $\pm 4B$ には加算しません。
- 再帰スタックはO(log(N+1))です。GCC/Clangの代表的な64bit環境ではノード64byteを、Nが正ならN以上の最小の2冪の2倍だけ確保します。get等の問合せも遅延伝搬のため非constです。
- 値をvectorで所有し、入力の寿命に依存しません。返り値は値で内部参照・iteratorは公開しません。移動元は長さ0になり、構築した値の代入で再利用できます。
- 添字と区間は呼び出し側で範囲内に収めてください。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include "blueberry/data-structure/segment-tree-beats.hpp"
int main() {
  blueberry::SegmentTreeBeats tree(std::vector<long long>{1, 5, -2});
  tree.chmin(0, 3, 3); // {1,3,-2}
  tree.chmax(0, 3, 0); // {1,3,0}
  tree.add(1, 3, 2);   // {1,5,2}
  assert(tree.prod(0, 3) == 8);
  assert(tree.min(0, 3).value() == 1);
  assert(tree.max(0, 3).value() == 5);
  assert(!tree.min(1, 1));
  tree.set(0, 4);
  assert(tree.get(0) == 4);
}
```
{% endraw %}

<details class="api-operation" id="construct" markdown="1">
<summary><code>SegmentTreeBeats(const vector&lt;long long&gt;&amp; values = {})</code> — O(N)</summary>

valuesをコピーして構築します。省略時は長さ0です。

{% raw %}
```cpp
blueberry::SegmentTreeBeats tree(std::vector<long long>{1, 2, 3});
```
{% endraw %}

注意点: 長さ・数値の上限は概要の通りです。

</details>

<details class="api-operation" id="copy-construct" markdown="1">
<summary><code>SegmentTreeBeats(const SegmentTreeBeats&amp; other)</code> — O(N)</summary>

格納値・集約を独立に複製します。以降の更新は相互に影響しません。

{% raw %}
```cpp
auto copy = tree;
```
{% endraw %}

注意点: 各ノードの保持情報もコピーします。コピー元は変更しません。

</details>

<details class="api-operation" id="copy-assign" markdown="1">
<summary><code>SegmentTreeBeats&amp; operator=(const SegmentTreeBeats&amp; other)</code> — O(N + Ndst)</summary>

既存内容を破棄して独立コピーに置き換え、自身への参照を返します。

{% raw %}
```cpp
auto copy = tree;
copy = tree;
```
{% endraw %}

注意点: 自己代入も可能。Ndstは代入前の宛先の要素数です。

</details>

<details class="api-operation" id="move-construct" markdown="1">
<summary><code>SegmentTreeBeats(SegmentTreeBeats&amp;&amp; other)</code> — O(1)</summary>

格納領域の所有権を移動します。移動元は空となり再利用できます。

{% raw %}
```cpp
auto moved = std::move(tree);
```
{% endraw %}

注意点: 内部参照は公開しません。std::moveには<utility>をincludeします。

</details>

<details class="api-operation" id="move-assign" markdown="1">
<summary><code>SegmentTreeBeats&amp; operator=(SegmentTreeBeats&amp;&amp; other)</code> — O(Ndst)</summary>

宛先の内容を破棄して所有権を移動し、自身への参照を返します。移動元は空です。

{% raw %}
```cpp
auto moved = tree;
moved = std::move(tree);
```
{% endraw %}

注意点: 自己move代入は何もしません。Ndstは代入前の宛先の要素数です。

</details>

<details class="api-operation" id="destruct" markdown="1">
<summary><code>~SegmentTreeBeats()</code> — O(N)</summary>

所有する値と領域をすべて破棄します。

{% raw %}
```cpp
{ auto copy = tree; } // スコープ末尾で破棄
```
{% endraw %}

注意点: 通常は明示呼出ししません。共有所有権や外部バッファへの依存はありません。

</details>

<details class="api-operation" id="size" markdown="1">
<summary><code>int tree.size() const</code> — O(1)</summary>

配列長を返します。

{% raw %}
```cpp
assert(tree.size() >= 0);
```
{% endraw %}

注意点: 更新では長さは変わりません。

</details>

<details class="api-operation" id="chmin" markdown="1">
<summary><code>void tree.chmin(int l, int r, long long x)</code> — 償却 O(log²(N+1))</summary>

区間内の各値をmin(a[i],x)に置換します。

{% raw %}
```cpp
tree.chmin(0, tree.size(), 3);
```
{% endraw %}

注意点: 空区間は何もしません。xは厳密に±2^60の内側。 単一呼出しの最悪O(N)。

</details>

<details class="api-operation" id="chmax" markdown="1">
<summary><code>void tree.chmax(int l, int r, long long x)</code> — 償却 O(log²(N+1))</summary>

区間内の各値をmax(a[i],x)に置換します。

{% raw %}
```cpp
tree.chmax(0, tree.size(), 0);
```
{% endraw %}

注意点: 空区間は何もしません。xは厳密に±2^60の内側。 単一呼出しの最悪O(N)。

</details>

<details class="api-operation" id="add" markdown="1">
<summary><code>void tree.add(int l, int r, long long x)</code> — O(log(N+1))</summary>

区間内の全要素へxを加算します。

{% raw %}
```cpp
tree.add(0, tree.size(), 1);
```
{% endraw %}

注意点: 空区間は無変更。更新後の要素の範囲と内部中間値の条件を守ってください。

</details>

<details class="api-operation" id="prod" markdown="1">
<summary><code>long long tree.prod(int l, int r)</code> — O(log(N+1))</summary>

区間和を返します。

{% raw %}
```cpp
assert(tree.prod(0, 0) == 0);
```
{% endraw %}

注意点: 返す和がlong longに収まること。遅延伝搬を行うためnonconstです。

</details>

<details class="api-operation" id="min" markdown="1">
<summary><code>optional&lt;long long&gt; tree.min(int l, int r)</code> — O(log(N+1))</summary>

区間最小値。空ならnulloptを返します。

{% raw %}
```cpp
assert(!tree.min(0, 0));
```
{% endraw %}

注意点: 非空なら.value()で取得できます。nonconstです。

</details>

<details class="api-operation" id="max" markdown="1">
<summary><code>optional&lt;long long&gt; tree.max(int l, int r)</code> — O(log(N+1))</summary>

区間最大値。空ならnulloptを返します。

{% raw %}
```cpp
assert(!tree.max(0, 0));
```
{% endraw %}

注意点: 非空なら.value()で取得できます。nonconstです。

</details>

<details class="api-operation" id="all-prod" markdown="1">
<summary><code>long long tree.all_prod() const</code> — O(1)</summary>

全体の和を返します。長さ0なら0です。

{% raw %}
```cpp
auto total = tree.all_prod();
(void)total;
```
{% endraw %}

注意点: 返す和がlong longに収まること。

</details>

<details class="api-operation" id="get" markdown="1">
<summary><code>long long tree.get(int p)</code> — O(log(N+1))</summary>

位置pの値を返します。

{% raw %}
```cpp
if (tree.size()) { auto x = tree.get(0); (void)x; }
```
{% endraw %}

注意点: 0<=p<N。値で返し、遅延伝搬を行います。

</details>

<details class="api-operation" id="set" markdown="1">
<summary><code>void tree.set(int p, long long x)</code> — O(log(N+1))</summary>

位置pの値をxに置換します。

{% raw %}
```cpp
if (tree.size()) tree.set(0, 5);
```
{% endraw %}

注意点: 0<=p<N。xは厳密に±2^60の内側。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

- [公式Range Chmin Chmax Add Range Sum](https://judge.yosupo.jp/problem/range_chmin_chmax_add_range_sum)に対応。
- 固定seedのvector愚直解で全操作・空区間・負値・コピー/移動・大きな遅延加算を確認します。
- [NyaanのBeats](https://nyaannyaan.github.io/library/segment-tree/segment-tree-beats.hpp.html)と[公開上位提出204482](https://judge.yosupo.jp/submission/204482)を設計比較に用い、標準的な第2極値のアルゴリズムを独立実装しています。
- 公開ソースは転記していません。

</details>
