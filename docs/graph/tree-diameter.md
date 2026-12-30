---
title: Tree Diameter
documentation_of: //blueberry/graph/tree-diameter.hpp
---

[カテゴリへ戻る]({{ '/categories/graph.html' | relative_url }})

## 概要

非負重みの木の直径長と頂点列を求めます。入力は各無向辺を同じ重みで両方向に1回ずつ登録した連結木とし、空入力も許可します。自己ループ・多重辺・負重みは扱いません。

Nを頂点数とすると、時間・追加メモリは最悪O(N)です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`tree_diameter`](#diameter) | O(N) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- `N <= INT_MAX`、端点は`[0,N)`とします。
- Tはゼロ初期化・加算・比較・コピーが可能で、加算と順序が非負距離として整合する型とします。全パス長がTに収まる必要があります。
- 二回の非再帰走査で求めます。ACLには木の直径APIがありません。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include "blueberry/graph/tree-diameter.hpp"
int main() {
  std::vector<std::vector<std::pair<int,long long>>> g(3);
  g[0] = {{1,2}}; g[1] = {{0,2},{2,3}}; g[2] = {{1,3}};
  auto [length, path] = blueberry::tree_diameter(g);
  assert(length == 5 && path.size() == 3);
}
```
{% endraw %}

<details class="api-operation" id="diameter" markdown="1">
<summary><code>tree_diameter(graph)</code> — O(N)</summary>

最大重み和と、そのパス上の頂点番号を端点から順に返します。同値の最適パスの選択は保証しません。
空グラフは `{T{}, {}}`、1頂点は `{T{}, {0}}`、全辺が0の木では1頂点だけを返すことがあります。

{% raw %}
```cpp
std::vector<std::vector<std::pair<int,int>>> singleton(1);
auto result = blueberry::tree_diameter(singleton);
assert(result.first == 0 && result.second == std::vector<int>{0});
```
{% endraw %}

注意点: 入力を変更・保持せず、返却値は独立して所有します。NaNを含む浮動小数点は不可で、丸め誤差の影響は利用者が管理します。
整数の加算オーバーフローを検出しません。Tの各演算をO(1)として最悪O(N)、償却ではありません。
</details>

<details class="library-notes" id="exact-distance" markdown="1">
<summary>実践例　距離がちょうど K の頂点を一つ求める（ABC267 F）</summary>

[Exactly K Steps](https://atcoder.jp/contests/abc267/tasks/abc267_f?lang=ja) では、
辺の長さがすべて 1 の木で、各質問 `(u, K)` に対して距離 K の頂点を一つ、なければ `-1` を出力します。
木は固定で、`2 ≤ N ≤ 200000`、`1 ≤ Q ≤ 200000`、`1 ≤ u, K ≤ N` です。

[公式解説](https://atcoder.jp/contests/abc267/editorial/4714) は直径の両端をそれぞれ根にして祖先を調べます。
ここでは `tree_diameter` が返す直径列 `p[0..d]` を使い、直径の辺を除いた各枝を 1 回だけ DFS します。
質問を頂点ごとにまとめて先読みできれば、直径の計算を含めて合計時間・追加メモリは O(N + Q) です。

頂点 u から直径に入る位置を `p[i]`、そこまでの距離を h とします。
同様に別の頂点 v が `p[j]` から距離 b の枝にあると、直径の最大性より `b ≤ min(j, d-j)` です。
したがって `dist(u,v) ≤ h + abs(i-j) + b ≤ h + max(i, d-i)` となり、遠い方の端点で等号が成立します。
その端点までの道を 1 辺ずつ進めば、存在するすべての距離を実現できます。

- `t = K - h` が 0 以下なら、枝の根から u への経路で深さ `-t` の頂点を返します。
- 正なら `p[i-t]` か `p[i+t]` の範囲内の方を返します。両方とも範囲外なら解はありません。

直径上の頂点に先に印を付け、別の枝へは移動しません。
スタックを後入れ先出しにすると、深さ h の頂点を取り出したとき `path[0..h)` にその祖先が残ります。
`first` と `next` で同じ始点の質問をたどり、`ans` を入力順に出力します。

{% raw %}
```cpp
#include <iostream>
#include <utility>
#include <vector>
#include "blueberry/graph/tree-diameter.hpp"
int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  int n, q;
  std::cin >> n;
  std::vector<std::vector<std::pair<int, int>>> g(n);
  for (int i = 1; i < n; ++i) {
    int u, v;
    std::cin >> u >> v;
    --u; --v;
    g[u].emplace_back(v, 1);
    g[v].emplace_back(u, 1);
  }
  auto [d, p] = blueberry::tree_diameter(g);
  std::cin >> q;
  std::vector<int> first(n, -1), next(q), k(q), ans(q, -1);
  for (int j = 0; j < q; ++j) {
    int u;
    std::cin >> u >> k[j];
    if (k[j] > d) continue;
    --u;
    next[j] = first[u];
    first[u] = j;
  }
  std::vector<char> seen(n);
  for (int v : p) seen[v] = true;
  std::vector<int> path(n);
  std::vector<std::pair<int, int>> stack;
  for (int i = 0; i <= d; ++i) {
    stack.emplace_back(p[i], 0);
    while (!stack.empty()) {
      auto [v, h] = stack.back();
      stack.pop_back();
      path[h] = v;
      for (int j = first[v]; j != -1; j = next[j]) {
        int t = k[j] - h;
        if (t <= 0) ans[j] = path[-t] + 1;
        else if (t <= i) ans[j] = p[i - t] + 1;
        else if (i + t <= d) ans[j] = p[i + t] + 1;
      }
      for (auto [w, cost] : g[v]) if (!seen[w]) {
        seen[w] = true;
        stack.emplace_back(w, h + 1);
      }
    }
  }
  for (int v : ans) std::cout << v << '\n';
}
```
{% endraw %}

**適用の限界**　重みが 2, 2, 1 の 3 辺からなる星では、中心から距離 1 の頂点は直径の外にあります。
また、最小番号の指定や全解列挙には両端までの道だけでは足りません。
辺の長さがすべて 1 でオンライン処理が必要なら、重みを除いた隣接リストで HLD を構築します。
両端点までの距離を確認し、距離が K 以上の端点 v に対して
[`hld.jump(u, v, K)`]({{ '/blueberry/graph/heavy-light-decomposition.hpp.html#jump' | relative_url }}) を呼ぶと 1 問 O(log N) です。
HLD なら質問列の保存も不要で、小さな木に大量の質問が来るときはこの方が速い場合があります。
[比較スクリプト](https://github.com/blueberry1001/Blueberry-library/blob/main/benchmark/perf_20261212_tree_distance.py) で、
HLD、両端からの DFS、上の枝ごとの DFS を同じ入力で比較できます。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証</summary>

## 出典・検証 {#出典検証}

[CP-Algorithmsの木直径](https://lib.cp-algorithms.com/cp-algo/tree/diameter.hpp.html) と
[Nachiaの木直径](https://nachiavivias.github.io/cp-library/cpp/tree/tree-diameter.html)
の木DP・パス復元APIを調査し、非負重みに対象を限定した二回走査の独自実装。コードの転用はありません。
[Library Checker](https://judge.yosupo.jp/problem/tree_diameter) と全点対距離による乱択比較で検証します。
測定は [graph-batch-two](https://github.com/blueberry1001/Blueberry-library/blob/main/benchmark/graph-batch-two.md)。

</details>
