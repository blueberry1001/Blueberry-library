# 最小巡回シフトと時計の回転判定

基準は main の `44daf967395dba1632ad1a25769c32746b4992ac`、新しいヘッダは
`a9e5437287540438a4cfa06ca0e43c37d5f427c3`。
既存の `lyndon_factorization` と `prefix_function` の本体は同一。
ACL `864245a00b00dd008d1abfdc239618fdb7d139da` に最小巡回シフトのAPIはない。

## 測定条件

Linux x86-64、AMD EPYC 9V74、GCC 14.2.0、Clang 19.1.7、libstdc++、
`-std=gnu++20 -O2 -DNDEBUG`。CPU 2固定で試行0を暖機とし、先行順を変えて各12回。
`std::mt19937` のseedは20261212。表は `steady_clock` の中央値（ms）。
[GCC](gcc.csv)・[Clang](clang.csv)のCSVに全試行、最小・中央値・最大、実行数とチェックサムを収録した。
全66条件で4方式のチェックサムが一致した。測定には入力生成と入出力を含めていない。
共有CPUで長い外れ値があり、僅差には意味を持たせていない。

## index

[CSES Minimal Rotation](https://cses.fi/problemset/task/1110/) のような巡回列の正規化で、
同じ最小列になる開始位置が複数あるときは [UVa 719](https://onlinejudge.org/external/7/719.pdf) に合わせて最小添字を選ぶ。
文字列の出力は含めず、添字を求めてチェックサムに加える時間を測る。実行数は `max(1,500000/N)`。
英小文字、二値、98%の偏り、全同一、周期8、末尾だけ・先頭だけ異なる列、4値整数、広域整数を使用した。

| mode | 操作 | 追加領域 |
| --- | --- | --- |
| 0 | 2倍列の実体を作り既存のLyndon分解 | O(N) |
| 1 | 折り返すビューに既存のLyndon分解 | 境界配列が最悪O(N) |
| 2 | 2倍列上のDuval法を直接実装し、因子の先頭だけを保持 | O(1) |
| 3 | 新APIの2候補比較。後ろの候補が末尾をまたぐまでは折り返し計算を省く | O(1) |

mode 0,1 は長さNの列を2回繰り返したときに位置N−1を含む因子の左端を、その因子の長さで割った余りを使う。
最小回転の原始根をwとすればwはLyndon語で、2倍列の中央を覆うwの繰り返しは1個ずつ因子になる。
最左添字を得るため周期での剰余を取る（例 `abab` は2を周期2で割って0）。
ベンチ内の2倍列を扱うmodeは2Nがintに収まる入力に限定した。

| 入力 | N | GCC 0 → 3 | Clang 0 → 3 |
| --- | ---: | ---: | ---: |
| 英小文字 | 32 | 4.030 → 0.986 | 3.292 → 1.045 |
| 二値 | 4096 | 2.595 → 1.859 | 2.898 → 1.908 |
| 英小文字 | 1000000 | 6.249 → 0.796 | 2.860 → 0.839 |
| 二値 | 1000000 | 6.784 → 3.692 | 8.799 → 3.745 |
| 周期8 | 1000000 | 4.546 → 0.842 | 1.433 → 0.903 |
| 末尾だけ異なる | 1000000 | 4.098 → 0.851 | 1.349 → 0.851 |
| 広域整数 | 300000 | 1.985 → 0.163 | 0.570 → 0.219 |

mode 3 は mode 0,1 の両方より全54条件で中央値が小さかった。
追加領域が同じ mode 2 との比較ではGCC 26/27、Clang 20/27で短縮した。
Clangの周期8・100万文字は mode 2 が0.554 ms、mode 3 が0.903 msで直接Duval法が速い。
候補の大小順を維持しない方法や常に折り返しを確認する方法も予備試験した。
全件に同じ処理を使い、アルファベットやCPUによる実装の切り替えは行わない。

## clock

[NCPC 2014 H Clock Pictures](https://ukiepc.info/2014/ncpc2014problems.pdf#page=17) と同じく、
角度は0以上360000未満の相異なる整数で、時計ごとの針の長さは等しく区別がつかないとする。
回転だけで2枚が一致するかを判定する。入力の並び順はシャッフルした。
equalは一様に選んだ集合の回転、independentは独立な2集合、clusterは連続した角度の集合の回転。
入力から表現への変換、整列、判定、作業領域解放をすべて含めて各1回測る。

- 間隔列は角度を昇順に整列し、末尾から先頭への差を含む巡回差分を作る。全体はO(N log N)。
- 0/1列は角度の範囲をM=360000として、各位置の針の有無を長さMの配列に記録する。全体はO(N+M)。
- KMPは `prefix_function` で前処理し、もう片方の列を巡回して最初の一致で終了する。
  正規化は両方の最小回転の開始位置を使って比較し、個々の回転列の実体は作らない。

| compiler | 針の本数 | 形状 | 0 間隔＋KMP | 1 間隔＋正規化 | 2 0/1＋KMP | 3 0/1＋正規化 |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| gcc | 4096 | equal | 0.323 | 0.318 | 2.007 | 1.082 |
| clang | 4096 | equal | 0.340 | 0.316 | 2.891 | 1.209 |
| gcc | 200000 | equal | 23.311 | 23.999 | 3.421 | 3.133 |
| clang | 200000 | equal | 23.858 | 22.879 | 4.364 | 3.347 |
| gcc | 200000 | independent | 24.034 | 22.712 | 5.197 | 2.947 |
| clang | 200000 | independent | 23.856 | 22.825 | 5.677 | 2.865 |
| gcc | 200000 | cluster | 22.385 | 22.535 | 1.521 | 1.521 |
| clang | 200000 | cluster | 23.052 | 22.470 | 2.465 | 1.584 |

20万本では整列の省略が大きく効いた。0/1列同士で比べると、GCCの20万本clusterは
KMP 1.521 ms、正規化1.521 msで同程度だった。4096本では間隔列を作る方が短時間で済む。
角度が重複する場合は0/1列では個数を表せない。反転を許す問題では別途逆順の確認も必要になる。

## 再現方法

リポジトリのルートからBashで実行する。CPU番号とClangのコマンド名は環境に合わせる。
出力は操作、N、分布、実行数、チェックサム、合計msの順。試行番号0を除いて各行の時間を集計する。

```bash
set -eu
d=$(mktemp -d)
mkdir "$d/base"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry/string | tar -x -C "$d/base"
for cc in g++ clang++-19; do
  p="$d/$cc"
  mkdir "$p"
  for v in 0 1 2 3; do
    inc="$d/base"
    if (( v%2 )); then inc=.; fi
    "$cc" -std=gnu++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow -iquote "$inc" \
      -DROTATION=$v benchmark/perf_20261212_str_rotation.cpp -o "$p/$v"
  done
  for i in {0..12}; do
    case $((i%4)) in
      0) order="0 1 2 3" ;;
      1) order="1 3 0 2" ;;
      2) order="2 0 3 1" ;;
      3) order="3 2 1 0" ;;
    esac
    for v in $order; do taskset -c 2 "$p/$v" >"$p/$v.$i"; done
  done
done
```

## 検証方法

[check.cpp](check.cpp) は引数なしで二値列を長さ16まで全列挙し、最小・最大の巡回シフトと
Lyndon分解から得る添字を愚直解と比較する。整数列1万件には同値類を持つ比較も使う。
[Boothによる訂正](https://www.cs.ubc.ca/~ksbooth/PUB/LCS.shtml) の反例も含めた。
`--rotation` はCSES、`--index` はUVa、`--clock` はClock Picturesの標準入出力。
`--lc` はLibrary CheckerのLyndon分解を出力し、併せて最小回転の添字と各因子の最小性を検査する。
公式チェッカーが直接判定するのは分解の境界で、最小巡回シフトの検査はローカルのassertによる。
`LC_ROOT` は生成済み問題リポジトリ（使用版 `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3`）のパス。

```bash
set -eu
d=$(mktemp -d)
f=benchmark/results/perf_20261212_str_rotation/check.cpp
lc="$LC_ROOT/string/lyndon_factorization"
for cc in g++ clang++-19; do
  for std in gnu++20 gnu++23; do
    "$cc" "-std=$std" -O2 -D_GLIBCXX_ASSERTIONS -Wall -Wextra -Werror -Wshadow -I. "$f" -o "$d/check"
    "$d/check"
    for x in "$lc"/in/*.in; do
      name=$(basename "$x" .in)
      "$d/check" --lc <"$x" >"$d/actual"
      "$lc/checker" "$x" "$d/actual" "$lc/out/$name.out"
    done
  done
done
g++ -std=gnu++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I. "$f" -o "$d/san"
"$d/san"
make -s bundle SOURCE="$f" >"$d/bundle.cpp"
g++ -std=gnu++20 -O2 "$d/bundle.cpp" -o "$d/check"
echo acab | "$d/check" --rotation
```
