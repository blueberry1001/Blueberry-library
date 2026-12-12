# パターンとの最長共通接頭辞長

[#111](https://github.com/blueberry1001/Blueberry-library/pull/111) の `00fea80ed39cda8edd7cc943523c611d3b4139fa` が基準。
追加した `z_match(text, pattern)` は拡張Z（exKMP）で、[Luogu P5410](https://www.luogu.com.cn/problem/P5410)
で求める2配列のうち本文側を直接得られる。パターン側は従来の `z_algorithm(pattern)` で求める。
[AtCoder ABC257 G](https://atcoder.jp/contests/abc257/tasks/abc257_g) では、許される長さが1から一致長までの
全整数なので、到達可能な右端を広げるだけで最小分割数を求められる。
この問題の[公式解説](https://atcoder.jp/contests/abc257/editorial/4246)でもZ法が使われている。

## 比較方法

- `base` は #111 の `blueberry::z_algorithm`、`acl` は ACL `864245a00b00dd008d1abfdc239618fdb7d139da`
  の `atcoder::z_algorithm`。どちらも最初にパターンを本文長N以下に切り詰め、必要な容量を確保し、
  パターンと本文を連結する。区切りは入れず、参照時の上限をパターン長Mとする。
- `head` は追加した `blueberry::z_match`。一致長Lがそれまでに構築した範囲を超えるとき、
  パターンを参照するビューに既存の `z_algorithm` を使う。2LとMとNの最小値まで構築するので、
  短い一致しかない入力でパターン全体を前処理せずに済む。本文・パターン自体のコピーは不要。
- `lcp` はN個の値を先頭から格納したvectorを得る時間。連結版は既存vectorの先頭に移動して短縮する。
  `abc257g` ではどの実装も配列を直接参照して最小分割数を求める時間まで含む。
  入力生成、結果全体のハッシュ計算、結果vectorの破棄、入出力は含まない。
- `std::mt19937` のseedは20261212。英小文字・二値の一様乱数、95%偏り、全同一、
  一致がパターン末尾で途切れる列、周期7、先頭文字なし、2のべき乗の位置だけ異なる列、
  長さ1〜min(M,256)のランダムな接頭辞をつなげた本文、4値整数・広域整数を使った。
  ABC257 G用の本文も同じ規則で生成し、乱数列が解なしになる場合を含む。
- Linux x86-64、AMD EPYC 9V74、GCC 14.2.0 / Clang 19.1.7、libstdc++、`-std=gnu++20 -O2 -DNDEBUG`。
  CPU 2固定。各版1回暖機後、実行順を変えて12回。1条件あたり `max(1, 500000/N)` 回の
  `steady_clock` 経過時間を合計した。共有環境で外れ値があるため、全試行と最小・中央値・最大を
  [GCC](gcc.csv) / [Clang](clang.csv) のCSVに残した。単位はms。

## 結果と使い分け

全120条件で4方式のチェックサムが一致した。`head` が `base` より短かったのはGCCで40/60、
Clangで46/60、`acl` より短かったのは両コンパイラで60/60だった。以下は中央値（ms）。

| 操作と入力 | N | M | GCC base → head | Clang base → head |
| --- | ---: | ---: | ---: | ---: |
| LCP・英小文字 | 32 | 16 | 1.469 → 0.874 | 1.781 → 0.885 |
| LCP・英小文字 | 500000 | 500000 | 1.745 → 0.720 | 2.002 → 0.825 |
| LCP・二値 | 500000 | 500000 | 5.583 → 2.718 | 6.025 → 2.747 |
| LCP・広域整数 | 500000 | 500000 | 2.328 → 0.578 | 2.713 → 0.593 |
| LCP・全同一 | 500000 | 128 | 0.656 → 0.302 | 0.710 → 0.303 |
| LCP・英小文字 | 500000 | 128 | 0.565 → 1.023 | 0.625 → 1.025 |
| LCP・末尾だけ不一致 | 500000 | 500000 | 1.206 → 1.935 | 1.411 → 1.962 |
| ABC257 G・接頭辞を連結 | 500000 | 500000 | 1.394 → 1.038 | 1.396 → 0.767 |
| ABC257 G・接頭辞を連結 | 500000 | 128 | 0.962 → 1.620 | 0.913 → 1.376 |

本文とパターンが同じ程度の長さで短い一致が多いと前処理を大幅に省ける。
一方、短いパターンでは元の連結版でも前処理が軽く、長い一致が末尾で切れる列では
追加のZ配列を構築するため遅くなる場合がある。既存の `z_algorithm` は変更していない。

`initial` は `f4c3642`、`head` は `493883e` のヘッダ。
後者では同一文字だけのパターンの完全一致をまとめて処理した。
N=500000、M=128の全同一で `initial` はGCC 1.483、Clang 1.064 msだった。
一部の入力では分岐追加で遅くなる。さらに共通関数に切り出して末尾で直接Z配列を書き込む案も調べたが、
既存の単列版でGCCの先頭文字が再出現しない50万文字が0.161から0.307 msに悪化したため見送った。
この最後の値は別の予備試験（各9回の中央値）。

## 再現

リポジトリのルートからBashで実行。上記のACLを `.deps/ac-library` に用意し、
コンパイラ名とCPU番号は環境に合わせる。標準出力は操作、N、分布-M、呼び出し数、チェックサム、msの順。
試行番号0を除いて各行の時間を集計する。

```bash
set -eu
d=$(mktemp -d)
mkdir "$d/base" "$d/initial"
git archive f4c364293dc0169150322813f35d4d9c5e4eeae0 blueberry/string | tar -x -C "$d/initial"
git archive 00fea80ed39cda8edd7cc943523c611d3b4139fa blueberry/string | tar -x -C "$d/base"
for cc in g++ clang++-19; do
  p="$d/$cc"
  mkdir "$p"
  flags=(-std=gnu++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow -isystem .deps/ac-library benchmark/perf_20261212_str_z_match.cpp)
  "$cc" "${flags[@]}" -iquote "$d/base" -o "$p/base"
  "$cc" "${flags[@]}" -iquote "$d/base" -DZ_ACL -o "$p/acl"
  "$cc" "${flags[@]}" -iquote . -DZ_MATCH -o "$p/head"
  "$cc" "${flags[@]}" -iquote "$d/initial" -DZ_MATCH -o "$p/initial"
  for i in {0..12}; do
    case $((i%4)) in
      0) order="base head acl initial" ;;
      1) order="head initial base acl" ;;
      2) order="acl base initial head" ;;
      3) order="initial acl head base" ;;
    esac
    for v in $order; do taskset -c 2 "$p/$v" >"$p/$v.$i"; done
  done
done
```

## 差分検証

[check.cpp](check.cpp) は長さ0〜8の二値列（NULと0xff）同士を全列挙し、乱数5000組と段階的に
一致長が増える入力も使う。各位置の愚直な比較と分割DPで検証する。異種整数列、仮想的に長さ
`INT_MAX` のパターン、`vector<bool>` も検査する。検証ビルドでは `assert` を有効にする。

`--lc` は [Library Checker Z Algorithm](https://judge.yosupo.jp/problem/zalgorithm) の入力を読み、
先頭の答えNに続いて `z_match(sの2文字目以降, s)` を出す。既存verifyは元の関数を使い続ける。
下の `lc` は生成済みの問題ディレクトリに合わせる。使用した問題リポジトリは
`6a94d97d96c5857de0c4b2a96ff85b49062ce9d3`。

```bash
set -eu
f=benchmark/results/perf_20261212_str_z_match/check.cpp
d=$(mktemp -d)
lc="${LC_ROOT}/string/zalgorithm"
for cc in g++ clang++-19; do
  for std in gnu++20 gnu++23; do
    "$cc" "-std=$std" -O2 -D_GLIBCXX_ASSERTIONS -Wall -Wextra -Werror -Wshadow -I. "$f" -o "$d/check"
    "$d/check"
    for x in "$lc"/in/*.in; do
      name=$(basename "$x" .in)
      "$d/check" --lc <"$x" >"$d/answer"
      "$lc/checker" "$x" "$d/answer" "$lc/out/$name.out"
    done
  done
done
g++ -std=gnu++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I. "$f" -o "$d/san"
"$d/san"
make -s bundle SOURCE="$f" >"$d/bundled.cpp"
g++ -std=gnu++20 -O2 "$d/bundled.cpp" -o "$d/bundle"
"$d/bundle"
```
