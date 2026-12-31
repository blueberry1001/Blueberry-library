---
title: Offline Fenwick Tree 2D
documentation_of: //blueberry/data-structure/offline-fenwick-tree-2d.hpp
---

[カテゴリへ戻る]({{ '/categories/data-structure.html' | relative_url }}) · [共通ガイド]({{ '/guide.html' | relative_url }})

## 概要

更新座標を先に列挙できる疎な2次元点の、点加算と半開矩形の和を扱います。TはT{}を零とする加法可換群です。構築後は更新・問合せを任意順に行えますが、座標は追加できません。未知の更新座標には [Dynamic Fenwick Tree 2D]({{ '/blueberry/data-structure/dynamic-fenwick-tree-2d.hpp.html' | relative_url }}) を使います。

Pは入力点数、Nは重複除去後の点数。構築はO(P log(P+1)+N log(N+1))、更新・和は最悪O(log²(N+1))、保持メモリはO(N log(N+1))です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`OfflineFenwickTree2D<T,`](#construct) | O(P log(P+1) + N log(N+1)) |
| [`bit.size`](#size) | O(1) |
| [`bit.add`](#add) | O(log²(N+1)) |
| [`bit.pref`](#pref) | O(log²(N+1)) |
| [`bit.sum`](#sum) | O(log²(N+1)) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- ACLの1次元Fenwickをそのまま使えない疎な2次元座標向けです。座標が分かる場合はこの版を第一候補にしてください。
- `OfflineFenwickTree2D<T, Coord = long long>` のTにはコピー・`+=`・`+`・`-`、Coordには一貫した大小・等値比較が必要です。整数座標を推奨し、浮動小数点のNaNは使えません。負座標・重複座標に対応し、座標への±1演算はしません。
- `P,N < 2^30` を前提とします。比較・算術は定数時間とし、途中の和・差もTに収めてください。符号付き整数のオーバーフローは不可です。
- 構築では点を (x, y) の辞書順に整列して重複を除き、x ごとの昇順の y 列を用意します。幅 1, 2, 4, … の隣接する同じ長さの区間を順にマージし、重複を除いた和集合を右端のノードに残します。各段で読む要素数は最大 N なので、最初のソートと点の重複除去を終えた後の構築は O(N log(N+1)) です。
- 構築中は入力バッファを含めO(P+N log(N+1))メモリを使います。重複除去後に入力の余剰容量を解放します。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include "blueberry/data-structure/offline-fenwick-tree-2d.hpp"
int main() {
  blueberry::OfflineFenwickTree2D<long long> bit({{1, 2}, {3, 4}, {1, 2}});
  bit.add(1, 2, 5);
  bit.add(3, 4, 7);
  assert(bit.size() == 2);
  assert(bit.sum(0, 0, 3, 4) == 5); // [0,3) × [0,4)
  assert(bit.pref(4, 5) == 12);     // x < 4, y < 5
  bit.add(1, 2, -2);
  assert(bit.sum(1, 2, 2, 3) == 3);
}
```
{% endraw %}

<details class="api-operation" id="construct" markdown="1">
<summary><code>OfflineFenwickTree2D&lt;T, Coord&gt; bit(vector&lt;pair&lt;Coord, Coord&gt;&gt; points)</code> — O(P log(P+1) + N log(N+1))</summary>

更新する全座標を渡します。順序は任意で、重複はまとめられます。重みはすべて零です。

{% raw %}
```cpp
blueberry::OfflineFenwickTree2D<long long, int> bit({{2, -1}, {8, 3}});
blueberry::OfflineFenwickTree2D<long long> empty({});
```
{% endraw %}

注意点: 空入力は有効です。引数は値で受け取り、`std::move(points)` で入力のコピーを避けられます。
構築後は入力の寿命に依存せず、通常のコピーは独立した状態を持ちます（O(N log(N+1))）。
参照を返す操作はなく、更新で利用者の参照が無効化されることはありません。

</details>

<details class="api-operation" id="size" markdown="1">
<summary><code>int bit.size() const</code> — O(1)</summary>

重複を除いた登録点数を返します。更新回数やx座標の種類数ではありません。

{% raw %}
```cpp
int registered_points = bit.size();
```
{% endraw %}

注意点: 空構築なら0。加算によって登録点数は変わりません。

</details>

<details class="api-operation" id="add" markdown="1">
<summary><code>void bit.add(Coord x, Coord y, const T&amp; value)</code> — O(log²(N+1))</summary>

登録済みの点 `(x,y)` の重みに `value` を加えます。負の加算も可能です。

{% raw %}
```cpp
bit.add(1, 2, 5LL);
bit.add(1, 2, -5LL);
```
{% endraw %}

注意点: xとyがそれぞれ登録されているだけでは不十分で、**組 `(x,y)` 自体**を構築時に登録してください。
未登録点の更新は契約違反です（assertで検出）。空構築に対しては更新できません。
更新ごとの動的メモリ確保はありません。

</details>

<details class="api-operation" id="pref" markdown="1">
<summary><code>T bit.pref(Coord x, Coord y) const</code> — O(log²(N+1))</summary>

登録点のうち `point.x < x && point.y < y` の重みの総和を返します。

{% raw %}
```cpp
long long prefix = bit.pref(4, 5);
```
{% endraw %}

注意点: 境界は登録座標でなくてもよく、該当点がなければ `T{}` です。
最大整数座標上の点を含めたい場合は、その座標より大きい境界を表せる `Coord` を選んでください。
半開区間のため、境界そのものにある点は含みません。

</details>

<details class="api-operation" id="sum" markdown="1">
<summary><code>T bit.sum(Coord left, Coord down, Coord right, Coord up) const</code> — O(log²(N+1))</summary>

矩形 `[left,right) × [down,up)` の重みの総和を返します。引数の順番はLibrary Checkerと同じです。

{% raw %}
```cpp
long long rectangle = bit.sum(0, 0, 4, 5);
assert(bit.sum(0, 0, 0, 5) == 0);
```
{% endraw %}

注意点: `left <= right`, `down <= up` が必要です。幅または高さが0なら `T{}` を返します。
問い合わせ座標の事前登録は不要です。4つのprefixを包除するため、途中の差も `T` に収めてください。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

- [Library Checker: Point Add Rectangle Sum](https://judge.yosupo.jp/problem/point_add_rectangle_sum)
- `tests/random/offline-fenwick-tree-2d.cpp`: 点の全列挙との比較、負更新、重複、空矩形、整数座標の両端、コピーの独立性。
- 設計比較: [Nyaan FenwickRangeTree](https://github.com/NyaanNyaan/library/blob/master/data-structure-2d/fenwick-tree-on-range-tree.hpp) は登録点ごとの外側BIT、[suisen FenwickTree2D](https://github.com/suisen-cp/cp-library-cpp/blob/main/library/datastructure/fenwick_tree/fenwick_tree_2d.hpp) は密な格子。本実装は異なるx座標だけを外側BITに使い、各節点のyを圧縮する標準アルゴリズムを独立実装しています。密な全座標分の確保や、更新時のハッシュ表・節点確保を避けます。

</details>
