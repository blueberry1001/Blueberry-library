---
title: Lyndon Factorization
documentation_of: //blueberry/string/lyndon-factorization.hpp
---

[カテゴリへ戻る]({{ '/categories/string.html' | relative_url }})

## 概要

列を辞書順で非増加なLyndon語へ一意に分解します。Lyndon語は非空で、どの非自明な巡回シフトよりも辞書順で小さい語です。
巡回シフトのうち辞書順最小の開始位置だけを求めるには `minimum_rotation` を使えます。

長さNに対してどちらも時間O(N)、作業メモリO(1)です。分解の返り値はO(N)、開始位置は整数1個です。

## 操作一覧

| 操作 | 計算量 |
| --- | --- |
| [`lyndon_factorization`](#factorization) | O(N) |
| [`minimum_rotation(sequence, comp = std::less<>{})`](#minimum-rotation) | O(N) |

<!-- library-implementation -->

<details class="library-notes" markdown="1">
<summary>補足・制約</summary>

## 概要・前提 {#概要前提}

- ACLにはこの分解操作はありません。`std::string`、`std::string_view`、`std::vector<T>` など、`size()` とO(1)の添字アクセスが必要です。
- `0 <= N <= INT_MAX`、要素の比較はO(1)の厳密弱順序とします。
  分解は `<`、最小巡回シフトは指定した比較でどちらも小さくないときに同値とみなすため、`==` は不要です。
- stringの要素もそのchar型の `<` で比較します。非ASCII byteの順序を統一する場合は `vector<unsigned char>` を使います。

</details>

## 最小使用例

{% raw %}
```cpp
#include <cassert>
#include <functional>
#include <string>
#include <vector>
#include "blueberry/string/lyndon-factorization.hpp"
int main() {
  auto bounds = blueberry::lyndon_factorization(std::string("banana"));
  assert((bounds == std::vector<int>{0, 1, 3, 5, 6}));
  assert((blueberry::lyndon_factorization(std::vector<int>{}) == std::vector<int>{0}));
  std::string s = "baba";
  int i = blueberry::minimum_rotation(s);
  assert(i == 1 && s.substr(i) + s.substr(0, i) == "abab");
  assert(blueberry::minimum_rotation(s, std::greater<>{}) == 0);
  assert(blueberry::minimum_rotation(std::vector<int>{3, 1, 2, 1}) == 1);
  assert(blueberry::minimum_rotation(std::string{}) == 0);
}
```
{% endraw %}

<details class="api-operation" id="factorization" markdown="1">
<summary><code>std::vector&lt;int&gt; lyndon_factorization(const Sequence&amp; sequence)</code> — O(N)</summary>

境界列`{0,a1,...,N}`を返します。連続する境界`[a[i],a[i+1])`が1つの因子で、入力を変更しません。
空列では`{0}`、すべて同じ文字なら各1文字が因子です。Duval法の線形走査を用います。

{% raw %}
```cpp
std::string s = "abab";
auto bounds = blueberry::lyndon_factorization(s);
assert((bounds == std::vector<int>{0, 2, 4}));
```
{% endraw %}

注意点: 返り値は文字列片の借用ではなく整数境界の独立したvectorです。以後入力を書き換えれば、
その境界が新しい入力のLyndon分解になる保証はありません。
</details>

<details class="api-operation" id="minimum-rotation" markdown="1">
<summary><code>int minimum_rotation(sequence, comp = std::less&lt;&gt;{})</code> — O(N)</summary>

列を左へi要素ずらした `sequence[i..N) + sequence[0..i)` が辞書順最小になる、
最小の0始まりの添字iを返します。空列では0です。`std::greater<>{}` を渡すと最大の巡回シフトになります。

{% raw %}
```cpp
std::vector<int> gaps{7, 3, 5, 7, 3, 5};
int i = blueberry::minimum_rotation(gaps);
std::rotate(gaps.begin(), gaps.begin() + i, gaps.end());
assert((gaps == std::vector<int>{3, 5, 7, 3, 5, 7}));
```
{% endraw %}

たとえば [Clock Pictures](https://ukiepc.info/2014/ncpc2014problems.pdf#page=17) では
時計回りに整列した針の隣接角度差を、最後から最初への差も含めて並べます。
全体を回しても差の列は開始位置だけが変わるので、上のように正規化して比較できます。
角度が整数で針の位置が相異なるなら、各角度に針があるかを示す0/1列も同様に使えます。

実装は開始位置の候補iとj（i < j）を比べます。k文字一致してから一方が負けると、
その側の開始位置を0〜kだけ進めた各候補も相手を同じだけ進めた列に負けるため、まとめて除外できます。
比較が一周しても差がつかなければ、j−iが周期なのでiが最小の開始位置です。
一致するたびkが増え、不一致では候補の進み幅がkを超えるため全体でO(N)です。

注意点: 入力を変更せず、返り値は入力を参照しません。上例で `rotate` しているのは呼び出し側です。
比較関数は値渡しで、コピーと呼び出しをO(1)とします。添字の和には `unsigned` を使い、
Nが `INT_MAX` 以下なら最大の `2N-1` も範囲内です。

</details>

<details class="library-notes" markdown="1">
<summary>出典・検証・性能</summary>

## 出典・検証 {#出典検証}

- [Duval, Factorizing words over an ordered alphabet](https://doi.org/10.1016/0196-6774(83)90017-2)の線形アルゴリズム。
- [Library Checker Lyndon Factorization](https://judge.yosupo.jp/problem/lyndon_factorization)で検証。
- [Fastest提出394259](https://judge.yosupo.jp/submission/394259)もDuval型の線形走査を採用。
  大量出力ではI/Oも時間に影響するため、提出時間を関数本体の速度と混同しません。コードは独立実装です。
- `tests/random/string-expansion.cpp` は小文字列の全分割と巡回シフト比較により、結果の一意性まで検証します。
- 最小巡回シフトの使用例は [CSES Minimal Rotation](https://cses.fi/problemset/task/1110/) と
  [UVa 719](https://onlinejudge.org/external/7/719.pdf) です。後者では返り値に1を足して出力します。

</details>
