# 区間データ構造の測定（2026-12-12）

比較元は 44daf967395dba1632ad1a25769c32746b4992ac、比較先の5ヘッダは 4fbafdb 時点。重み付き版はその後の変更を含む。
Debian 13、Xeon Platinum 8573C の共有 VM、CPU 2 に固定。別コアで検証も実行した。
GCC 14.2 と Clang 19.1.7 の結果は別々に比較する。
各組を1回ずつウォームアップし、次の5組は先に走らせる版を交互に変えた。
乱数生成・I/O は計測外。各区間のプロセス CPU 時間を clock() で計測した（この環境は毎秒100万 tick）。
[全測定値](results/) は ms 単位の中央値、各5回の値、版間で照合したチェックサム。
ファイル名に clang- が付くのは Clang、他は GCC。構築後の問い合わせで結果を照合する。
短い区間は計時分解能や同じホストの負荷の影響を受ける。競技サイトでの提出時間は測定していない。

## 再現

リポジトリ直下で実行する。CPU 番号は手元に合わせる。

```sh
set -eu
work=$(mktemp -d)
mkdir "$work/base"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry | tar -x -C "$work/base"
for compiler in g++ clang++; do
  for lib in segment beats wavelet fenwick sparse weighted; do
    src=docs/development/measurements/perf_20261212_ds/perf_20261212_ds_$lib.cpp
    "$compiler" -I"$work/base" -std=gnu++20 -O2 -DNDEBUG "$src" -o "$work/before"
    "$compiler" -I. -std=gnu++20 -O2 -DNDEBUG "$src" -o "$work/after"
    taskset -c 2 python3 docs/development/measurements/perf_20261212_ds/perf_20261212_ds.py.txt "$lib" "$work/before" "$work/after" 5 >"$work/$compiler-$lib.csv"
  done
done
```

## 条件と実装

- Segment Tree は N=31,4096,200003、Q=200000。符号なし64bit和と非可換な一次関数合成を測った。mixed は約半分を点代入とした。左端の最下位の立っているビットはその位置から始まる最大の整列済みブロックの幅を表す。この幅が残りより大きくなれば、右端の下位ビットを順に消すと左端に達する。左右それぞれで従来と同じ節点を同じ順に畳み込み、最後に左右を合成する。左右の演算を実行する時系列は変わる。ACL segtree の各段両端を調べる方法とも違う。
- Segment Tree Beats は N=31,4096,100000、Q=30000,30000,50000。mix は chmin・chmax・加算・区間和を等確率、edge は端点偏重、ordered は初期値昇順、short は幅16以下。point は set/get 交互、add は加算と和、read は区間和のみ。一様な区間を代入として伝播し、非一様な区間だけ加算を蓄積する。値域の根拠は [API の補足](../../../data-structure/segment-tree-beats.md) にある。N=100000 のノード領域は 44,800,000 → 16,777,216 バイト。
- Wavelet Matrix は N=65,4096,200000 で、それぞれ同じ入力の構築を500,5,1回行った合計。各回に Q=100,4000,20000 の kth と freq を別に測った。全幅乱数、狭い値域、昇順、99%が0、全要素同値、両極値、32種類、交互の8分布。各段を64個ずつ詰め、全ビットが等しいときはまとめて安定分配する。最終段では次段の配列が不要。クエリの実装は変更していない。
- Fenwick Tree は N=31,4096,200003,524288、Q=300000。構築は floor(8Q/N)+1 回の構築・prefix 1回・破棄の合計。更新、一部16点への集中、両端、更新と区間和の混合、区間和の順で同じ木を使用。ACL の1始まりの親計算を0始まりの i | (i+1) に対応させ、要素の演算順を保つ。下限探索の分岐をなくす案は偏りがあると遅く、共通経路を消す案もランダム区間和で遅くなり不採用。
- Sparse Table は N=127,32769,500000、Q=max(250000,N) の min。右側ブロックのオフセットも段ごとに前計算し、各問の可変シフトを省く。追加は (bit_width(N)+1) 個の size_t。別実装の Disjoint Sparse Table は、末尾の右半分のないブロックを省く案や左右の集約を交互に進める案に大入力の構築改善がなく変更しなかった。

seed は Fenwick の 4512 と重み付き版の 1729 を除き 20261212。各ソースの生成手順を固定した。
全条件で速くはならない。例えば GCC の空区間和20万回は0.146→0.211 ms、
N=31 の全区間一次関数合成は3.131→3.515 ms、Beats の読取だけは25.280→27.171 ms
（変更後20.332〜50.131 ms）。全要素同値の Wavelet Matrix は段数が0で最適化の対象外。
GCC で N=500000 の Sparse Table 構築は17.022→17.732 ms、ランダム50万問は3.581→3.218 ms。
この規模の1回構築＋50万問では合算の短縮は確認できない。

## 重み付き Wavelet Matrix

N=65,4096,100000、Q=4096,4096,10000。符号付き64bitの重み、値は64bit整数または文字列。
全幅乱数、昇順、符号付き最小・最大値と乱数の混合、32種類、99%が0、同値、文字列を測った。
最初の Q 回の操作は25%の点加算と75%の矩形和。その後 Q 回の点加算を別に測り、再度求めた和も照合に使った。
全要素同値だと生成した値域が空になりチェックサムが常に0なので、正しさは別途乱択テストで確認した。

各段で問い合わせに使うのは安定分配後の 0 側の区間だけである。Fenwick Tree のセルは自分以前の要素のみから構築されるため、
1 側を保存せず更新も省ける。0 側での演算順と、全体の和を扱う木は変わらない。
構築時に最大 N 要素の重みの一時コピーが増える。保持する重みの数の削減幅は分布による。
N=10万の全幅乱数で構築・混合・点加算の順に GCC の中央値は 39.935→18.589、20.056→18.093、11.993→6.202 ms。
Clang は32.214→18.711、20.655→18.387、12.329→6.658 ms。N=65 の文字列の混合操作は Clang で1.608→1.782 ms。

## 正しさの再確認

専用テストは同じディレクトリの tests に収めた。既存の乱択テストと別に明示的に実行する。
非可換な合成の全区間比較、2冪前後、64ビット境界、±2^60 近傍の伝播、ユーザー定義型での演算を含む。

```sh
d=docs/development/measurements/perf_20261212_ds
python3 scripts/check_cpp.py random "$d"/tests/*.cpp --random-runs 5
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" \
  python3 scripts/check_cpp.py random "$d"/tests/*.cpp --compiler clang++ --standard gnu++23 --random-runs 5
```

## 公式入力でのプロセス全体の比較

共通基準と変更後（9516290）の既存 verify ドライバを同じ GCC 14.2、GNU++20、-O2 -DNDEBUG でビルドした。
公式問題リポジトリ 6a94d97d96c5857de0c4b2a96ff85b49062ce9d3 で生成した入力と期待出力を使用し、
毎回ファイルに出力して期待出力とバイト単位で照合した。初回の1組を除き交互に5組。
プロセス起動、標準入出力、構築、操作、破棄を含む。照合時間は含まない。
スクリプトは Linux 用。RSS は wait4 の ru_maxrss で、小規模な場合は exec 前のメモリも含み得る。

```sh
d=docs/development/measurements/perf_20261212_ds
problems=/path/to/library-checker-problems
python3 "$problems/generate.py" "$problems"/data_structure/{point_set_range_composite,point_add_range_sum,range_chmin_chmax_add_range_sum,range_kth_smallest,static_range_frequency,staticrmq,point_add_rectangle_sum}/info.toml
taskset -c 2 python3 "$d/official.py.txt" g++ "$work/base" "$problems" >"$work/official.csv"
```

[最初の8条件](results/official-first.csv)は重み付き版の追加前。
最大ランダム入力の実時間中央値で Beats が570.790→215.352 ms、Range Kth Smallest が138.192→113.075 ms。
Point Set Range Composite は266.139→255.304 ms、Point Add Range Sum は125.659→126.933 ms、
Static RMQ は123.669→123.568 ms で、操作単体と同じ割合では縮まらない。

[重み付き版を含めた再計測](results/official.csv)では他の検証と同時に走り、CPU の使用制限の影響が大きい。
最初の計測と時間を混ぜず、この回だけの比較とした。最大ランダム入力の重み付き版で
CPU 時間中央値433.485→355.187 ms、実時間中央値679.105→534.479 ms、最大RSSの中央値41936→32976 KiB。
Beats の同条件では最大RSSの中央値90624→35968 KiB。全出力は一致した。
