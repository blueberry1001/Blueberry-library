---
title: Minimum Spanning Forest
documentation_of: //blueberry/graph/minimum-spanning-forest.hpp
---

[カテゴリへ戻る]({{ "/categories/graph.html" | relative_url }})

## 概要

Kruskal法とACL `dsu`で無向重み付きグラフの最小全域森を求めます。負辺、多重辺、自己ループ、非連結グラフを許します。

Nを頂点数、Mを辺数とすると、最悪時間O(N+M log(M+1))（DSU部分は償却）、補助メモリO(N+M)です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`minimum_spanning_forest`](#forest) | O(N+M log(M+1)) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- 辺は`tuple<int,int,T>`の`(u,v,weight)`で、`u,v∈[0,N)`、N,Mはintに収まる必要があります。
- Tは厳密な大小比較と加算ができ、選ばれた重みの途中の和が収まる型を使います。
- 入力は変更しません。DSUを自作せず、ACLを使う薄い組合せです。
- 8192辺以上で、符号付きなら32-bit符号付き整数、符号なしなら32-bit符号なし整数に全ての重みが収まる整数型（boolを除く）は、重みが全て同じなら入力順、最大値と最小値の差が4095以下または重みが2種類なら数え上げ、それ以外なら基数ソートを使います。他の入力は比較ソートを使います。同じ重みの辺の順序は保証しません。
- 基数ソートでは最小値を引いた重みの上位8ビットで辺番号を安定に分け、軽いグループから処理します。各グループの中では下位24ビットを安定に整列すれば十分です。連結になったら後のグループを省きます。
- グループ別の経路では最大グループの辺数をWとして、辺番号M個に加え端点を含むW要素の作業配列を2本使います。Wが⌊M/4⌋以上、MがN−1未満、またはMが32768未満かつ8N未満のときは、重みと辺番号だけのM要素の配列を2本使って全体を整列します。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include "blueberry/graph/minimum-spanning-forest.hpp"
int main() {
  std::vector<std::tuple<int,int,long long>> edges{{0,1,4},{1,2,1},{0,2,2}};
  auto [cost, ids] = blueberry::minimum_spanning_forest(4, edges);
  assert(cost == 3 && ids.size() == 2);
}
```
{% endraw %}

<details class="api-operation" id="forest" markdown="1">
<summary><code>pair&lt;T, vector&lt;int&gt;&gt; minimum_spanning_forest(int n, const vector&lt;tuple&lt;int,int,T&gt;&gt;& edges)</code> — O(N+M log(M+1))</summary>

最小総費用と採用辺の入力中の添字を返します。入力の各連結成分を木にします。元の成分数 C に対し辺数は N−C。重み順に選択し、同じ重みの順序は保証しません。

{% raw %}
```cpp
auto [cost, ids] = blueberry::minimum_spanning_forest<long long>(2, {{0,1,-3}});
```
{% endraw %}

注意点: N=0 では辺なしに限り {0,{}}。孤立点は費用 0、自己ループは採用しません。返り値は入力を参照しない所有する値です。重みの総和のオーバーフローは検出しません。

</details>

## 応用　重みのしきい値ごとの連結性

重みがしきい値未満の辺だけを使うとき、採用された辺だけを同じ条件で残しても、連結成分は変わりません。Kruskal法で捨てる辺の両端は、その辺以下の重みの採用辺で既につながっています。「以下」の条件でも同様に成り立ちます。

例えば [ABC040 D](https://atcoder.jp/contests/abc040/tasks/abc040_d) では、建設年を負にした `long long` を重みとします。照会を年の降順に並べ、採用辺のうち重みが `-w` 未満のものを順次ACLの `dsu` に加えると、`size(v)` が答えです。年がちょうど `w` の辺は含めません。辺の削除や重みの変更を伴う照会にはこの方法をそのまま使えません。

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

[Library Checker](https://judge.yosupo.jp/problem/minimum_spanning_tree) の公式ケースと固定 seed を指定できる全列挙比較で検証します。
候補比較・一次資料・測定条件は [調査記録](https://github.com/blueberry1001/Blueberry-library/blob/main/docs/development/batch-three-graph-research.md) を参照してください。
[最速提出の調査と測定記録](https://github.com/blueberry1001/Blueberry-library/blob/main/docs/development/measurements/mst-radix-20261117/README.md) には、値域・入力形状ごとの比較と回帰を記録しています。

</details>
