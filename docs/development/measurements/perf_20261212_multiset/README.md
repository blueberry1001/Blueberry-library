# OrderedMultiset の探索・集約と全体実行時間

基準は main の `44daf967395dba1632ad1a25769c32746b4992ac`、変更実装は `a60fa04384a609905021e50c2132ea71ff263265`。公開 API、固定 seed、ノード表現、期待計算量と最悪計算量は従来通り。ACL に順位区間の非可換集約と同値要素の安定順序を併せ持つオンライン多重集合はないため、同じドライバで旧実装と比較した。

- 値削除は下限探索の左側を先にたどり、そこで消せなかった場合に現在の要素との同値性を判定する。最初の同値要素を消した経路だけ再集約する。削除ではノードを追加しないので、親の子添字への参照は有効なまま。空き添字は別の vector に積む。
- 境界と包含は候補添字を覚えて順位からの再探索を省く。挿入時に回転したら、回転内で更新済みの集約を再計算しない。
- 区間積は片側に収まるときその子だけを調べる。左部分木、現在値、右部分木の結合順を保ち、空区間の単位元との演算を省く。空の木では空区間だけが有効。

## 競技での用途

挿入と1個削除を繰り返して中央値・指定順位・次の値を求める処理は、重複を含む動的な集合で使える。合成ベンチの replace、duplicates、bounds でこれを測った。

[Point Set Range Composite](https://judge.yosupo.jp/problem/point_set_range_composite) の既存ドライバは、添字をキーにし、更新を同じ添字の削除・挿入に置き換えている。全添字が1個ずつ存在するため順位区間が添字区間と一致する。[巨大配列版](https://judge.yosupo.jp/problem/point_set_range_composite_large_array) では未更新位置が恒等写像なので、その位置を格納せずに済む。更新済みの各添字を1個だけ持ち、左右端の rank で区間を写す。比較には添字だけを使い、関数合成の順序は保持する。どちらもセグメント木を使う解法の代替になり、事前の座標圧縮は不要。ここで比較するのは同じ多重集合による旧版と新版であり、セグメント木に対する優位性は測っていない。

## 公式入力を使った全体比較

Debian 13、Xeon Platinum 8573C の共有環境。GCC 14.2.0 と Clang 19.1.7、`-std=gnu++20 -O2 -DNDEBUG`。各ドライバを版別にコンパイルし、入力ごとに両版を1回ずつ予熱後、実行順を毎回入れ替えた。起動、入出力、構築、全操作、終了を含む子プロセスの CPU 時間（wait4 の user + system）を使う。ファイルへの出力は予熱を含め毎回公式解答とバイト比較した。コンパイルと照合は計測外。経過時間と最大 RSS も CSV に収録。

3ドライバの9入力を同じ反復番号ごとに加算した値の中央値 [最小–最大]、単位 ms。ケースごとの中央値の和とは異なる。実際の利用頻度で重み付けした数値ではない。

|CPU 番号・回数|コンパイラ|main|変更後|短縮率|短縮回数|
|---|---|---:|---:|---:|---:|
|2・8回|GCC|5779.907 [5649.580–6099.719]|5338.941 [5302.909–5723.879]|7.63%|8/8|
|2・8回|Clang|5659.197 [5602.482–5981.469]|5313.209 [5258.924–5565.991]|6.11%|8/8|
|1・4回再計測|GCC|6056.132 [5910.859–6141.735]|5583.880 [5499.591–5604.313]|7.80%|4/4|
|1・4回再計測|Clang|5649.080 [5598.481–5726.480]|5356.669 [5316.002–5529.515]|5.18%|4/4|

CPU 2 のケース別中央値 ms。通常の合成は N=Q=500000（small のみ N=1、Q=1000）、巨大配列は N=10^9、Q=500000、両端優先度キューは N=Q=500000。

|問題・入力|GCC main → 変更後|Clang main → 変更後|
|---|---:|---:|
|点更新・関数合成 max_random_00|1300.5565 → 1120.8065|1265.855 → 1143.8805|
|同 small_00|2.422 → 2.3235|2.3365 → 2.3765|
|巨大配列 max_random_00|884.0785 → 816.072|892.888 → 807.9825|
|同 many_query_0_00|882.637 → 832.350|886.380 → 806.266|
|同 many_query_1_00|417.913 → 375.845|403.9125 → 377.653|
|同 dense_00|102.4255 → 103.7665|103.9185 → 103.717|
|両端優先度キュー random_n_max_q_max_00|798.2835 → 793.197|782.0145 → 786.446|
|同 random_n_max_q_max_many_pop_00|729.240 → 648.9155|680.505 → 651.581|
|同 random_n_max_q_max_small_value_00|615.5555 → 618.6555|652.4225 → 609.327|

通常の max_random_00 は GCC 1274.210–1367.594 → 1089.160–1191.780、Clang 1229.343–1315.102 → 1113.426–1170.032。これと巨大配列の上3件は各8回とも短縮した。両端優先度キューは値の削除や境界を使わず、特に many_pop の GCC は 652–1020 → 641–1033 とばらつきが大きい。GCC の dense と small_value、Clang の優先度キューの一様分布は 0.5–1.4% 延び、別コアでは短縮に転じた。Clang の小入力 small_00 は +1.7%、再計測でも 2.2925 → 2.462 ms（+7.4%）となった。再計測の Clang dense も +0.16%。小入力や両端操作全般の短縮は主張しない。

## 構築と操作の内訳

`bench.cpp` は long long キーと和。初期要素を全て挿入してから Q 件を処理し、`std::clock` で構築と操作を測定した。入力生成と最後の状態のハッシュ化・破棄は計測外。返り値と最後の状態を使ったチェックサムを両版で照合した。CPU 0、mt19937_64、seed 82000 で予熱、82001–82012 の12組を交互順で実行。N/Q は 31/30000、4096/50000、100003/100000。

|操作|内容|N=100003 の合計中央値 ms、GCC|同 Clang|
|---|---|---:|---:|
|replace|既存値を削除して挿入、中央値を参照|215.8385 → 174.2805|228.010 → 184.245|
|duplicates|8種類の値を入れ替え、順位を参照|117.5665 → 87.444|122.4505 → 90.535|
|bounds|約2割を入れ替え、残りで下限・上限・floor・包含を照会|128.7185 → 103.4495|128.605 → 97.111|
|range|順位削除と挿入、または区間積をほぼ半々|148.496 → 146.874|147.311 → 143.2205|
|short|昇順構築後に長さ8以下の区間積|54.2335 → 49.5755|55.457 → 48.522|
|miss|存在しない奇数を削除|104.290 → 85.874|106.1055 → 87.295|
|extremes|両端の片方を参照・順位削除して挿入|108.846 → 109.403|113.2435 → 108.681|
|kth|順位による参照|85.574 → 85.4495|87.182 → 84.985|

bounds は N=4096 で GCC 19.767 → 11.5775、Clang 20.5495 → 11.213、N=31 で GCC 5.083 → 2.9195、Clang 5.1725 → 2.6715。kth 単独はほぼ横ばい。GCC の extremes は N=4096 で +2.8%、N=31 で +6.2%。Clang の miss は N=31 で +6.7%。そこで N=31 のまま Q=300000、seed 85001–85012 に変えた。GCC の extremes は 37.123 [35.944–40.188] → 38.375 [36.611–41.404]（+3.4%、短縮3/12）、Clang の miss は 13.412 [11.975–14.454] → 13.9855 [13.113–16.492]（+4.3%、短縮1/12）と回帰が残った。

## 再現手順

リポジトリ直下で実行する。ACL は `.deps/ac-library` の `864245a00b00dd008d1abfdc239618fdb7d139da` を使った。Library Checker problems は `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3`。下の problems をその版のローカルコピーに合わせ、利用可能な CPU 番号を指定する。

```sh
set -eu
d=docs/development/measurements/perf_20261212_multiset
base=44daf967395dba1632ad1a25769c32746b4992ac
w=$(mktemp -d)
mkdir "$w/main" "$w/short"
git archive "$base" blueberry | tar -x -C "$w/main"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
for task in point_set_range_composite point_set_range_composite_large_array double_ended_priority_queue
do
  python3 "$problems/generate.py" "$problems/data_structure/$task/info.toml"
done
hashes=$PWD/$d/inputs.sha256
(cd "$problems" && sha256sum -c "$hashes")
sed -e 's/suite(31, 30000,/suite(31, 300000,/' -e '/suite(4096,/d' -e '/suite(100003,/d' "$d/bench.cpp" > "$w/short/bench.cpp"
sed 's/82000 + i/85000 + i/' "$d/run.py.txt" > "$w/short/run.py.txt"
for c in g++ clang++
do
  taskset -c 2 python3 "$d/official.py.txt" "$c" "$w/main" 8 "$problems" > "$w/official-$c.csv"
  taskset -c 1 python3 "$d/official.py.txt" "$c" "$w/main" 4 "$problems" > "$w/again-$c.csv"
  python3 "$d/summary.py.txt" "$w/official-$c.csv" 8 --official
  python3 "$d/summary.py.txt" "$w/again-$c.csv" 4 --official
  taskset -c 0 python3 "$d/run.py.txt" "$c" "$w/main" 12 > "$w/raw-$c.csv"
  python3 "$d/summary.py.txt" "$w/raw-$c.csv" 12 > "$w/$c.csv"
  taskset -c 0 python3 "$w/short/run.py.txt" "$c" "$w/main" 12 > "$w/s-$c.csv"
  python3 "$d/summary.py.txt" "$w/s-$c.csv" 12 --short > "$w/short-$c.csv"
done
```

`official-*.csv` と `again-*.csv` は反復別の記録。既存データの再集計だけなら上の `--official` の行で入力側の `$w` を `$d` に置き換える。`g++.csv` と `clang++.csv` および `short-*.csv` は集計済みで、反復番号順に全サンプル、構築時間、操作時間、両版共通のチェックサム（head 行）を残した。

### 試作時の記録

`pilot-*.csv` は初期案の合成4回・公式2回。`previous-*.csv` は比較対象を const 参照にし区間積の op の引数を従来の型に合わせた案の合成10回。試作のヘッダは変更実装から `first.patch.txt` または `second.patch.txt` をそれぞれ独立に適用すると復元できる。例えば `mkdir "$w/trial"`、`git archive HEAD blueberry | tar -x -C "$w/trial"`、`patch -d "$w/trial" -p1 < "$d/first.patch.txt"`。試作は別集計で、採用値には混ぜていない。

公式8回は2番目の案で実測した。その後ムーブ構築を明示的に削除した型も返せるように `std::move_if_noexcept` を使った。3ドライバ × 2コンパイラは修正前後で再ビルドした実行ファイルがそれぞれバイト一致した（`binaries.txt`）。別コア4回は最終版から再ビルドした。合成ベンチは GCC の実行ファイルが変化したため両コンパイラで12回ずつ取り直した。

## 正しさ

下記は冒頭の変数とリポジトリの検証環境を使用。昇順・降順の比較器、比較で同値でも値の異なる要素の安定順序、空の木、全区間の非可換合成、コピー専用型、コピー・移動・再利用、符号付き和の結合順を確認した。既存の公式ドライバ3件と全ヘッダの計68ケースをローカルの公式チェッカーで検証した。オンライン提出、MSVC、全問題の実行は対象外。

```sh
export CPPFLAGS="-I.deps/ac-library"
oj-bundle "$d/test.cpp" -I . -I .deps/ac-library > "$w/bundle.cpp"
for c in g++ clang++
do
  for std in gnu++20 gnu++23
  do
    "$c" -std="$std" -O2 -Wall -Wextra -Werror -Wshadow "$w/bundle.cpp" -o "$w/bundle"
    "$w/bundle" 20261212
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --random-runs 10 --random-timeout 30 "$d/test.cpp" tests/random/legacy-treap.cpp
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --random-runs 5 --random-timeout 30 "$d/test.cpp" tests/random/legacy-treap.cpp
python3 scripts/plan_verification.py --event-name pull_request --base "$base" --head HEAD --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/multiset --plan $w/plan.json"
python3 scripts/audit_verify_limits.py --report .verification/multiset/current.json --problem-repo "$problems" --output "$w/audit"
```
