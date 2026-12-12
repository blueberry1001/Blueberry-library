# Weighted Wavelet Matrix の偏った入力を再計測（2026-12-12）

対象は [#98](https://github.com/blueberry1001/Blueberry-library/pull/98) からの差分。
`main` は 44daf967395dba1632ad1a25769c32746b4992ac、`pr98` は 4dd25880187ce9ec63ba2deb84b53f9376a3ce65、`head` は a67e7b1a0c1030031d4ade8570804f92f8de34e9 のヘッダ。
今回の変更は重み付き版の構築だけ。公開 API、Fenwick Tree 本体、更新・照会、計算量は変えていない。

## 変更内容

- 異なる値が1種類なら、総和用 Fenwick Tree の構築と座標圧縮で完了する。
- 64個の圧縮順位が同じブロックは1個の順位から64ビットを作る。連続する63組がすべて一致するかを比較する。
- 中間段でビットがすべて同じブロックは、対応する側へ安定な順序でまとめてコピーする。混在時は作成済みのビット列を使って振り分ける。
- 最終段には次の段がない。0側に残す重みの個数だけ書き込み位置を進め、末尾を切り詰めて Fenwick Tree に渡す。i個を処理した時点で次の書き込み位置は i 以下なので範囲外には書かない。長さが64の倍数のときの rank 用の末尾ブロックも保持する。

## 測定

Xeon Platinum 8573C の共有 VM、Debian 13、CPU 2 固定。GCC 14.2 と Clang 19.1.7 の各 `-std=gnu++20 -O2 -DNDEBUG`。
別コアの検証作業やホスト側の負荷は変動する。下記はプロセス CPU 時間の中央値（ms）。版ごとの最小・最大、各回の値はリンク先の CSV から計算できる。
各ケースで1回暖機後、実行順を巡回・反転して全6順列を2回ずつ、各版12回実行した。
`std::mt19937_64(1729)`。初期重みは [-1000,1000]、加算は [-10,10]。
入力生成・結果検証・I/O・破棄は計時外。各回は構築と操作を分けて計時し、合計は各回で足してから中央値を求めた。
小規模入力は1回あたり max(1, floor(30000 / (N+Q))) 組の平均。全版のチェックサムが一致し、計時後に標本点の重みを愚直解とも比較した。

### 構築（N=10万、Q=0）

`min` は `a[i] = i % gap ? 0 : i + 1`。順位0の比率は左端の通り。

| 順位0 | GCC main → #98 → 今回 | Clang main → #98 → 今回 |
|---|---|---|
| 90% | 11.042 → 11.854 → 9.960 | 10.314 → 11.250 → 10.279 |
| 99% | 8.677 → 9.372 → 7.732 | 7.909 → 9.217 → 8.113 |
| 99.9% | 6.859 → 7.540 → 6.373 | 6.141 → 7.006 → 6.188 |
| 99.99% | 4.632 → 5.361 → 4.859 | 4.410 → 5.102 → 4.637 |

#98 からは両コンパイラで全4条件が短縮した。99.99% など一部は main に比べると遅い。

### 構築と操作の合計（N=10万、順位0が99.9%）

| Q | 加算率 | GCC #98 → 今回 | Clang #98 → 今回 |
|---|---|---|---|
| 1万 | 25% | 9.677 → 8.915 | 9.310 → 8.512 |
| 10万 | 0% | 32.724 → 30.470 | 29.909 → 29.006 |
| 10万 | 50% | 30.399 → 28.913 | 29.710 → 28.763 |
| 10万 | 100% | 30.064 → 29.903 | 30.121 → 29.296 |

[GCC](g++.csv) と [Clang](clang++.csv) の29条件には最大値・中央への集中、確率的に偏らせた列、二値、全同値、狭い値域、整列済み、全幅乱数、N=64〜30万も含む。
照会は半開区間の重み和。二値の境界は 0, 1, 2 から選び、全幅乱数では境界も全幅、`min` などでは [-N,N] から選ぶ。

### 別の乱数での追試

固定 seed の N=512、Q=512 の全幅乱数では、構築時間が GCC で4.7%、Clang で3.2%増える方向だった。
そこで [GCC](seeds-g++.csv) と [Clang](seeds-clang++.csv) の7条件を seed 0 で暖機し、1〜30で順序を交互に替えた。
小規模入力の平均回数の分子を30000から300000に増やした。
N=512 の構築中央値は2.1%、2.3%短縮し、総時間はそれぞれ +0.2%、−0.5%。Clang の N=64 の総時間は約0.00003 ms 増えた（30組中14組で短縮）。
N=Q=10万、99.9% 集中の加算のみでは、両コンパイラとも30組すべてで構築が短縮し、総時間の中央値は GCC で3.2%、Clang で2.5%短縮した。
全幅乱数の N=10万と30万はこの追試の全条件で総時間の中央値が短縮した。小差の優劣は断定できない。

## 見送った案

[試作結果](rejected.csv) の direct では非公開コンストラクタで0側の範囲だけを直接 Fenwick Tree に渡した。高さ1では重みを入力から直接読んだ。
N=Q=10万、99.9% が順位0、全操作が加算。構築中央値は GCC で 7.832 → 5.882、Clang で 7.087 → 5.498 と短縮した。
一方で総時間は GCC で 31.724 → 36.748、Clang で 29.621 → 34.964 と悪化した。どちらも #98 と同じ順序で添字を更新するが、メモリ配置などが異なる。原因は断定できない。
この試作は採用せず、Fenwick Tree と中間段の配列確保方法を #98 のままにした。非 const 左辺値からだけ代入可能な重みも [差分テスト](test.cpp) に含めた。

## 公式入力と既存の verify ドライバ

[初回5組](official.csv) では `many_queries_00` の CPU 時間の中央値が約3%増えたため、別に [20組](official20.csv) と [24組](official24.csv) を測定した。
GCC、各版1回暖機後に交互に実行し、プロセス起動と I/O を含め、毎回出力を公式解答とバイト比較した。`base` は #98。
20組の比較では全5入力の中央値が0.4〜0.9%増え、測定順による変化と他作業の影響が大きかった。
24組の CPU 時間の中央値 [最小–最大] を示す。RSS は KiB の中央値。

| 入力 | #98 | 今回 | 今回の方が短い組 | RSS #98 → 今回 |
|---|---|---|---|---|
| max_random_00 | 246.369 [238.480–293.612] | 248.596 [240.077–264.018] | 11/24 | 32980 → 32340 |
| xy_concentrate_00 | 153.720 [148.820–174.674] | 152.951 [149.120–178.598] | 13/24 | 27220 → 26706 |
| many_points_00 | 201.401 [195.997–238.034] | 200.774 [195.740–224.471] | 16/24 | 38484 → 37716 |
| many_queries_00 | 263.054 [250.910–360.931] | 265.733 [251.428–319.383] | 15/24 | 25554 → 25042 |
| power_of_2_00 | 151.569 [147.278–176.615] | 152.618 [147.585–175.027] | 10/24 | 14984 → 14728 |

24組では時間の中央値の差は −0.5% から +1.0% で、ばらつきの範囲が重なる。入出力を含む速度向上は確認できず、微小な回帰も否定できない。RSS は全120組で減少した。
オンライン提出はしていない。

## 再現手順

リポジトリ直下で実行する。CPU番号は環境に合わせる。
公式入力は `make verify` が生成する Library Checker 問題リポジトリ（計測時は 6a94d97d96c5857de0c4b2a96ff85b49062ce9d3）を使う。
`official.py.txt` は #98 の比較用関数を読み込む。

```sh
set -eu
d=docs/development/measurements/perf_20261212_wwm
work=$(mktemp -d)
mkdir "$work/main" "$work/base"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry | tar -x -C "$work/main"
git archive 4dd25880187ce9ec63ba2deb84b53f9376a3ce65 blueberry | tar -x -C "$work/base"
for c in g++ clang++; do
  taskset -c 2 python3 "$d/run.py.txt" "$c" 12 "$work/main" "$work/base" . > "$work/$c.csv"
  taskset -c 2 python3 "$d/seeds.py.txt" "$c" "$work/base" > "$work/seeds-$c.csv"
  for std in gnu++20 gnu++23; do
    "$c" -std="$std" -O2 -Wall -Wextra -Werror -Wshadow -I. "$d/test.cpp" -o "$work/test"
    "$work/test"
    python3 scripts/check_cpp.py random tests/random/weighted-wavelet-matrix.cpp \
      docs/development/measurements/perf_20261212_ds/tests/perf_20261212_ds_weighted.cpp \
      --compiler "$c" --standard "$std" --random-runs 10 --random-timeout 20
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" \
  python3 scripts/check_cpp.py random "$d/test.cpp" tests/random/weighted-wavelet-matrix.cpp \
    docs/development/measurements/perf_20261212_ds/tests/perf_20261212_ds_weighted.cpp \
    --compiler clang++ --standard gnu++23 --random-runs 5 --random-timeout 20
python3 scripts/plan_verification.py --base 4dd25880187ce9ec63ba2deb84b53f9376a3ce65 \
  --head HEAD --event-name pull_request --output "$work/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/wwm2 --plan $work/plan.json"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
for runs in 5 20 24; do
  taskset -c 2 python3 "$d/official.py.txt" g++ "$work/base" "$problems" "$runs" > "$work/official$runs.csv"
done
```
