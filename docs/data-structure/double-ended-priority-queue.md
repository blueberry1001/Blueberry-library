---
title: Double-Ended Priority Queue
documentation_of: //blueberry/data-structure/double-ended-priority-queue.hpp
---

[カテゴリへ戻る]({{ '/categories/data-structure.html' | relative_url }})

## 概要

重複を保持する優先度キューで、最小・最大の両方をO(1)で参照できます。`DoubleEndedPriorityQueue<T, Compare>` の比較器は厳密弱順序で、既定のstd::lessでは通常の最小・最大、逆順比較器では両者の意味も逆になります。

Nは要素数、Cは保持容量。pushは償却O(log(N+1))、pop_min/pop_maxは最悪O(log(N+1))、メモリはO(C)です。

## 両端から1個ずつ削除する場合

[Library Checker の Double-Ended Priority Queue](https://judge.yosupo.jp/problem/double_ended_priority_queue) は、初期列に対する追加と、現在の最小値または最大値を出力して1個だけ削除する操作を扱います。N と Q はそれぞれ最大 50 万。重複を持つため、同じ値の全要素を消さないようにします。

| 条件 | 選び方 |
| --- | --- |
| 両端の取得と削除だけをオンラインで行う | このクラスに初期列を渡せば O(N) で構築できます。先読み、値の圧縮、削除済みフラグが不要です。 |
| 使う端が片方だけ | 通常の `std::priority_queue` で足ります。 |
| 任意の値の削除や下限検索も必要 | `std::multiset` が便利です。重複のうち1個を消すにはイテレータを渡します。 |
| 2個の標準ヒープを併用する | 挿入 ID で削除済みを共有し、参照前に該当する先頭を全て捨てます。1操作で多くの要素を捨てる場合があり、記憶量は過去の挿入総数に依存します。 |
| キーが狭い整数域、または全追加キーを先読みできる | `FastSet` に出現中のキーを入れ、別配列で個数を管理できます。広い値域を座標圧縮する場合は先読みとソートの費用も含めて選びます。 |

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`DoubleEndedPriorityQueue`](#default) | O(1) |
| [`DoubleEndedPriorityQueue`](#vector) | O(N) |
| [`size`](#size) | O(1) |
| [`empty`](#empty) | O(1) |
| [`min`](#min) | O(1) |
| [`max`](#max) | O(1) |
| [`push`](#push) | O(log(N+1)) 償却 |
| [`pop_min`](#pop-min) | O(log(N+1)) |
| [`pop_max`](#pop-max) | O(log(N+1)) |
| [`clear`](#clear) | O(N) |
| [`reserve`](#reserve) | O(N) |

<details class="extra-operations" markdown="1">
<summary>その他の操作・型</summary>

| 操作 | 計算量 |
| --- | --- |
| [`DoubleEndedPriorityQueue`](#copy-constructor) | O(N) |
| [`operator=`](#copy-assignment) | O(N + M) |
| [`DoubleEndedPriorityQueue`](#move-constructor) | O(1) |
| [`operator=`](#move-assignment) | O(M) |

</details>

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 配列上のmin-max heapです。OrderedMultisetより機能を限定し、木のノードや順序統計・集約を持ちません。
- pushの比較回数はO(log(N+1))ですが、vectorの再確保を含む時間は償却評価です。通常の増加利用ではメモリO(N)で、clear後も容量は残ります。
- Tはコピー・交換可能で、既定構築は不要です。要素値の算術はしません。
- min/maxは空で呼べません。返すconst参照は破棄・代入または次の変更操作まで有効です。
- コピーは独立、ムーブ元は空です。比較器・要素の操作は例外を投げないことを前提とします。
- 降下時に孫が4個そろえば、まず孫の各対で優先される側を選びます。最小段の直下の子は自分の部分木の最大なので、最小の孫は両子以下です。最大段でも大小を逆にして同じことがいえます。子と孫が同値なら従来どおり子を先に選びます。安定順序は保証しません。
- 孫が3個以下なら、片方の子に子孫がない場合もあるため、子と存在する孫の全てを調べます。この場合に選ぶ孫は葉です。いずれの場合も孫と交換した後は、その親との順序を補正します。

## 操作の補足 {#操作の補足}

- Mはコピー・結合相手または置換前の保持量です。
- 型のコピー・演算・比較をO(1)とします。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <vector>
#include "blueberry/data-structure/double-ended-priority-queue.hpp"
int main() {
  blueberry::DoubleEndedPriorityQueue<int> tree(std::vector<int>{4, 1, 7, 1});
  assert(tree.min() == 1 && tree.max() == 7);
  tree.pop_min(); tree.pop_max(); tree.push(9);
  assert(tree.size() == 3 && tree.min() == 1 && tree.max() == 9);
}
```
{% endraw %}

<details class="api-operation" id="default" markdown="1">
<summary><code>DoubleEndedPriorityQueue(Compare compare = {})</code> — O(1)</summary>

比較器を保持した空heapを作る。

{% raw %}
```cpp
blueberry::DoubleEndedPriorityQueue<int> tree;
```
{% endraw %}

注意点: 比較器は以後同じ順序を与えること。

</details>

<details class="api-operation" id="vector" markdown="1">
<summary><code>DoubleEndedPriorityQueue(const std::vector&lt;T&gt;&amp; values, Compare compare = {})</code> — O(N)</summary>

配列をコピーし、bottom-upでheap化する。

{% raw %}
```cpp
blueberry::DoubleEndedPriorityQueue<int> tree(std::vector<int>{3, 1, 2});
```
{% endraw %}

注意点: 空入力・重複も有効。

</details>

<details class="api-operation" id="copy-constructor" markdown="1">
<summary><code>DoubleEndedPriorityQueue(const DoubleEndedPriorityQueue&amp; other)</code> — O(N)</summary>

内容を複製する。更新は互いに独立。

{% raw %}
```cpp
DoubleEndedPriorityQueue copy(tree);
```
{% endraw %}

注意点: 空状態のコピーも可能。

</details>

<details class="api-operation" id="copy-assignment" markdown="1">
<summary><code>DoubleEndedPriorityQueue&amp; operator=(const DoubleEndedPriorityQueue&amp; other)</code> — O(N + M)</summary>

代入元 N 要素で置換し、自身への参照を返す。M は置換前の保持量。

{% raw %}
```cpp
copy = tree;
```
{% endraw %}

注意点: 自己代入は内容を保つ。返された参照は代入先が生存する間有効。

</details>

<details class="api-operation" id="move-constructor" markdown="1">
<summary><code>DoubleEndedPriorityQueue(DoubleEndedPriorityQueue&amp;&amp; other)</code> — O(1)</summary>

所有権を移し、元を空状態にする。

{% raw %}
```cpp
DoubleEndedPriorityQueue moved(std::move(tree));
```
{% endraw %}

注意点: <utility> が必要。空状態の意味は概要を参照。

</details>

<details class="api-operation" id="move-assignment" markdown="1">
<summary><code>DoubleEndedPriorityQueue&amp; operator=(DoubleEndedPriorityQueue&amp;&amp; other)</code> — O(M)</summary>

古い保持要素 M 個の破棄を含めて置換し、自身への参照を返す。

{% raw %}
```cpp
moved = std::move(tree);
```
{% endraw %}

注意点: 自己ムーブ代入は内容を保つ。元は空になる。参照の寿命は代入先の寿命と同じ。

</details>

<details class="api-operation" id="size" markdown="1">
<summary><code>std::size_t size() const</code> — O(1)</summary>

重複込みの要素数。

{% raw %}
```cpp
auto n = tree.size();
```
{% endraw %}

注意点: 空なら0。

</details>

<details class="api-operation" id="empty" markdown="1">
<summary><code>bool empty() const</code> — O(1)</summary>

空なら true。

{% raw %}
```cpp
bool none = tree.empty();
```
{% endraw %}

注意点: clear/move後も利用可能。

</details>

<details class="api-operation" id="min" markdown="1">
<summary><code>const T&amp; min() const</code> — O(1)</summary>

Compare順の最小要素を参照。

{% raw %}
```cpp
auto value = tree.min();
```
{% endraw %}

注意点: 非空。保持参照は次の変更操作で無効になり得る。

</details>

<details class="api-operation" id="max" markdown="1">
<summary><code>const T&amp; max() const</code> — O(1)</summary>

Compare順の最大要素を参照。

{% raw %}
```cpp
auto value = tree.max();
```
{% endraw %}

注意点: 非空。1要素では min と同じ要素。

</details>

<details class="api-operation" id="push" markdown="1">
<summary><code>void push(const T&amp; value)</code> — O(log(N+1)) 償却</summary>

要素を1個追加。

{% raw %}
```cpp
tree.push(4);
```
{% endraw %}

注意点: vector再確保を含む単発の最悪は O(N)。

</details>

<details class="api-operation" id="pop-min" markdown="1">
<summary><code>void pop_min()</code> — O(log(N+1))</summary>

最小要素を1個削除。返り値はない。

{% raw %}
```cpp
tree.pop_min();
```
{% endraw %}

注意点: 非空。値が必要なら先に min をコピーする。

</details>

<details class="api-operation" id="pop-max" markdown="1">
<summary><code>void pop_max()</code> — O(log(N+1))</summary>

最大要素を1個削除。返り値はない。

{% raw %}
```cpp
tree.pop_max();
```
{% endraw %}

注意点: 非空。重複のうち1個だけ消す。

</details>

<details class="api-operation" id="clear" markdown="1">
<summary><code>void clear()</code> — O(N)</summary>

全要素を破棄し容量を保持。

{% raw %}
```cpp
tree.clear();
```
{% endraw %}

注意点: 空でも有効。

</details>

<details class="api-operation" id="reserve" markdown="1">
<summary><code>void reserve(std::size_t capacity)</code> — O(N)</summary>

必要に応じて容量を確保する。

{% raw %}
```cpp
tree.reserve(1000);
```
{% endraw %}

注意点: 既存容量以下なら O(1)。容量以上のメモリを確保できること。参照が無効化され得る。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

- [Sartaj Sahni: Double-Ended Priority Queues](https://www.cise.ufl.edu/~sahni/dsaaj/enrich/c13/double.htm)
  に挙げられた heap 系設計を比較し、min/max の深さを交互に持つ min-max heap を独立実装。
- Library Checker [Double-Ended Priority Queue](https://judge.yosupo.jp/problem/double_ended_priority_queue)。
- `tests/random/specialized-structures.cpp` で std::multiset、重複、逆順比較器、bulk構築と比較。

</details>
