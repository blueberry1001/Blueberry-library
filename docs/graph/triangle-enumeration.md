---
title: Triangle Enumeration
documentation_of: //blueberry/graph/triangle-enumeration.hpp
---

[カテゴリへ戻る]({{ '/categories/graph.html' | relative_url }})

## 概要

単純無向グラフの三角形を重複なく列挙します。自己ループ・多重辺は禁止です。

Nを頂点数、Mを辺数とすると、最悪時間O(N+M√M)にcallbackの処理時間を加え、作業メモリO(N+M)を使います。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`enumerate_triangles`](#enumerate) | O(N+M√M) + callback |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 端点は`[0,N)`、`N,M <= INT_MAX`とします。多重辺は実行時に検査しません。
- 三角形があれば、辺の向きに沿って出次数が2以上の頂点と、入次数・出次数の両方が正の頂点が存在します。どちらかの条件を満たす頂点がなければ隣接配列の構築前に終了します。
- 次数と頂点番号の順で辺を向き付け、入力順を保つように後ろから隣接配列を埋めます。出次数が2未満の頂点からは三角形を作れないため、次の辺の探索を省きます。全三角形を内部保存しません。ACLには対応機能がありません。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include "blueberry/graph/triangle-enumeration.hpp"
int main() {
  int count = 0;
  blueberry::enumerate_triangles(3, {{0,1},{1,2},{0,2}},
    [&](int a, int b, int c) { assert(a != b && b != c && a != c); ++count; });
  assert(count == 1);
}
```
{% endraw %}

<details class="api-operation" id="enumerate" markdown="1">
<summary><code>enumerate_triangles(n, edges, emit)</code> — O(N+M√M) + callback</summary>

各三角形につき `emit(int a,int b,int c)` を1回同期呼び出しします。三頂点は異なりますが番号順・列挙順は保証しません。
空グラフや三角形なしは呼び出し0回。戻り値はvoid。入力を変更せずコールバックや入力への参照を保持しません。

{% raw %}
```cpp
long long count = 0;
blueberry::enumerate_triangles(0, {}, [&](int, int, int) { ++count; });
assert(count == 0);
```
{% endraw %}

注意点: 集計型のオーバーフローは利用者が管理してください。実行中に入力を変更するコールバックは禁止。
次数はintですが単純グラフでは N-1 以下です。計算量は最悪値です。
</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

[hitonanodeの次数による向き付け](https://hitonanode.github.io/cplib-cpp/other_algorithms/enumerate_triangles.hpp.html) と
[maspypyの三角形列挙](https://maspypy.github.io/library/enumerate/triangle.hpp) を調査し、次数順DAGと頂点マークによる独自実装を採用。
コードの転用はありません。[Library Checker](https://judge.yosupo.jp/problem/enumerate_triangles) と三重ループの乱択比較で検証します。
測定は [graph-batch-two](https://github.com/blueberry1001/Blueberry-library/blob/main/benchmark/graph-batch-two.md)。

</details>
