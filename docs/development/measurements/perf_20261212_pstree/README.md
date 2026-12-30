# PersistentSegmentTree の区間積

基準は `44daf967395dba1632ad1a25769c32746b4992ac`、実装は `2757459208515ef0f4328622eed4df4be548ad5e`。変更は既存の区間積とそれを使う一点参照に限定した。ACL の通常の segtree は任意の版を保持しないため、同じドライバの旧版を比較対象とした。

## 実際の利用例

[Rectangle Sum](https://judge.yosupo.jp/problem/rectangle_sum) では、点を x 順に整列して y を座標圧縮し、各点の重みを y の位置に加えるたびに新しい版を作る。すると x が右端未満の版と左端未満の版で同じ y 区間の和を取り、前者から後者を引けば長方形和になる。問い合わせのソートは不要で、前処理後に任意の順で答えられる。点は前処理時に既知で、和の差を取れることが条件。任意のモノイドにこの差分を一般化はできない。

もう一方の [Point Set Range Composite](https://judge.yosupo.jp/problem/point_set_range_composite) は、係数の配列から構築して最新版で更新と非可換な区間積を繰り返す。履歴を必要としない問題でのコストも含めた。前者は2版を使い、後者は最新版だけを使う。別のアルゴリズムとの速度差は測っていない。

## 分割の根拠

空区間は版と境界を検査してから単位元を返す。空でない [a,b) が左右の一方に収まる間はその子だけを調べ、区間が中点 m をまたぐ最初のノードで左側の [a,m) と右側の [m,b) に分ける。その後はそれぞれ片方の端だけが変わる。全部を使う部分木は保持している積を直接コピーし、未構築の部分木は番兵の単位元を使う。

部分積の順番と結合の括弧を保ったまま、範囲外の単位元との演算を省く。完全被覆した子の積は T の値として op に渡し、旧版と同じ右辺値の引数を維持する。演算は結合的で両側単位元を持つことが前提。op の呼び出し回数に依存する副作用は維持しない。API、ノードの配置、使用メモリのオーダー、版の管理、構築・更新は従来通り。区間積は O(log(N+1))。

## 公式入力での全体比較

Xeon Platinum 8573C 共有環境、Debian 13、CPU 2 固定、GCC 14.2.0 / Clang 19.1.7、`-std=gnu++20 -O2 -DNDEBUG`。他のコアでドキュメント生成も進行していた。入力ごとに両版を1回予熱し、実行順を入れ替えながら8組。両版とも入力と出力の SHA-256 を公式 hash.json と照合した。既存の verify をそのまま使い、プロセス起動、入出力、座標圧縮・整列を含む構築、全操作、終了を測る。コンパイルと照合は計測外。wait4 の user + system で測った CPU 時間を反復番号ごとに合計した中央値 [最小–最大] ms を示す。

|問題・入力数|コンパイラ|main|変更後|短縮率|
|---|---|---:|---:|---:|
|長方形和5件|GCC|3260.727 [3107.276–3425.389]|2484.458 [2421.663–2578.593]|23.81%|
|同上|Clang|2792.5225 [2700.088–2896.047]|2264.149 [2138.110–2358.366]|18.92%|
|関数合成4件|GCC|1366.2285 [1309.537–1395.404]|1222.5415 [1181.722–1257.476]|10.52%|
|同上|Clang|1304.9945 [1264.737–1352.683]|1195.694 [1155.213–1247.103]|8.38%|
|計9件|GCC|4593.174 [4501.292–4807.377]|3695.2035 [3651.036–3811.549]|19.55%|
|計9件|Clang|4103.3395 [3975.614–4201.462]|3462.8075 [3335.153–3543.301]|15.61%|

各行で全8組短縮。9入力の経過時間合計の中央値は GCC 4690.0765 → 3812.78、Clang 4175.33 → 3531.1335 ms。最大 RSS は各反復で9入力の最大値を取った中央値が GCC 138252 → 138248 KiB、Clang 138252 → 138252 KiB でほぼ同じ。小入力の RSS は起動時に親プロセスの影響を受ける。

|問題・入力|N / Q|GCC 中央値 ms|Clang 中央値 ms|
|---|---|---:|---:|
|長方形 max_random_00|200000 / 200000|1289.9815 → 915.9535|1058.259 → 867.923|
|同 xy_concentrate_00|200000 / 200000|1037.7285 → 798.275|920.734 → 718.401|
|同 n_131072_00|131072 / 200000|510.4525 → 436.0195|446.2595 → 401.3525|
|同 random_02|53336 / 120203|387.0425 → 296.460|347.508 → 261.577|
|同 small_00|693 / 299|3.0505 → 3.0665|2.7625 → 2.696|
|合成 max_random_00|500000 / 500000|842.0665 → 766.4235|802.1955 → 744.6975|
|同 random_02|53336 / 382347|406.089 → 348.2085|386.9055 → 338.174|
|同 random_03|429249 / 25839|112.657 → 101.1505|111.125 → 110.7715|
|同 small_00|1 / 1000|2.4775 → 2.6275|3.151 → 3.543|

小入力では関数合成が GCC +6.05%、Clang +12.44%。操作に対して構築が大きい関数合成 random_03 は Clang で短縮3/8組にとどまった。入力により効果は異なる。

## 合成入力と追加比較

`bench.cpp` は符号なし64ビットの和を使い、構築と全10万操作の CPU 時間を std::clock で測定。入力生成、終了時の全版の積の照合と破棄は含めない。返り値と全版の積で作るチェックサムは両版で一致。CPU 2、mt19937_64、seed 79200 の予熱後に 79201–79210 の10組を交互順で実行。基本は過去の任意の版で4操作ごとに1回の加算、残りは区間積。linear は最新版だけを使い、point は get、short は長さ8以下、prefix と suffix は片端固定。read と updates はそれぞれ区間積だけ・加算だけ。INT_MAX のみ一様な単位元から構築した。

- 乱択区間は N=257 で GCC 20.0825 → 13.863 ms、Clang 20.4455 → 15.3815 ms。N=65537 で 51.0585 → 36.2175 / 57.384 → 39.543 ms。INT_MAX で 37.722 → 31.567 / 37.6075 → 35.81 ms。
- N=65537 の get は GCC 39.218 → 28.92 / Clang 34.806 → 32.217 ms、空区間は 34.846 → 17.649 / 34.9435 → 18.306 ms。
- **25% の加算と 75% の prod(0,N) を混ぜる full** は GCC +1.71%、Clang +5.62%。更新のみは GCC +2.18%、Clang −0.84%。CPU 1、seed 83501–83512 の12組で取り直すと full は GCC +5.58%、Clang −7.98%、更新のみは GCC −2.35%、Clang +8.31%。同じ再測で N=65537 の乱択区間は両方で12/12組短縮した。N=1 は Clang +4.16% から再測で −4.00% に反転した。
- `updates.cpp` は更新のみを別プログラムで確認する。両コンパイラで版ごとの実行ファイルがバイト一致した（`updates.txt`）。複数モードを含むベンチで観測した更新のみの差には測定のばらつきやコード配置も影響し得る。
- 片側の子を省くだけの初案では大規模ランダムな長方形和に回帰も出た。[試作の差分と生ログ](https://github.com/blueberry1001/Blueberry-library/tree/6e60cc7136d715ad8640eabcf5b7aa1263f0de09/docs/development/measurements/perf_20261212_ds_trials) は別ブランチに保存した。ここでの集計には混ぜていない。

## 再現

リポジトリ直下で実行する。Library Checker problems は `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3`、ACL は `.deps/ac-library` の `864245a00b00dd008d1abfdc239618fdb7d139da`。CPU 番号は環境に合わせる。

```sh
set -eu
base=44daf967395dba1632ad1a25769c32746b4992ac
d=docs/development/measurements/perf_20261212_pstree
w=$(mktemp -d)
mkdir "$w/main" "$w/controls"
git archive "$base" blueberry | tar -x -C "$w/main"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
for p in rectangle_sum point_set_range_composite
do
  python3 "$problems/generate.py" "$problems/data_structure/$p/info.toml"
done
cp "$d/bench.cpp" "$d/run.py.txt" "$d/report.py.txt" "$w/controls/"
patch -p1 -d "$w/controls" < "$d/controls.patch.txt"
for c in g++ clang++
do
  taskset -c 2 python3 "$d/official.py.txt" "$c" "$w/main" 8 "$problems" > "$w/official-$c.csv"
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" 10 > "$w/syn-$c.csv"
  taskset -c 1 python3 "$w/controls/run.py.txt" "$c" "$w/main" 12 > "$w/recheck-$c.csv"
  python3 "$d/report.py.txt" "$w/official-$c.csv" 8
  python3 "$d/report.py.txt" "$w/syn-$c.csv" 10 --synthetic
  python3 "$w/controls/report.py.txt" "$w/recheck-$c.csv" 12 --synthetic
  "$c" -std=gnu++20 -O2 -DNDEBUG -I"$w/main" "$d/updates.cpp" -o "$w/$c-main"
  "$c" -std=gnu++20 -O2 -DNDEBUG -I. "$d/updates.cpp" -o "$w/$c-head"
  cmp "$w/$c-main" "$w/$c-head"
  "$w/$c-main" 20261212
  "$w/$c-head" 20261212
  sha256sum "$w/$c-main" "$w/$c-head"
done
```

保存済みの CSV だけを再集計するには、上の report.py.txt を実行する3行で CSV の入力先を `$w` から `$d` に変える。再測用には controls.patch.txt を適用したディレクトリを使う。欠測、重複、合成チェックサムの不一致はエラーにする。公式解答との照合は実行時に行う。

## 正しさ

`test.cpp` は版ごとに保持した素朴な写像と、非可換の関数合成を比較する。空列、両端、2のべき乗の前後、INT_MAX の疎な配列、過去版の分岐、既定構築・代入不可の型、比較用の法を保持した演算、演算の引数の値カテゴリを検証する。

```sh
export CPPFLAGS="-I.deps/ac-library"
oj-bundle "$d/test.cpp" -I . -I .deps/ac-library > "$w/bundle.cpp"
for c in g++ clang++
do
  for std in gnu++20 gnu++23
  do
    "$c" -std="$std" -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow "$w/bundle.cpp" -o "$w/bundle"
    "$w/bundle" 20261212
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --jobs 1 --random-runs 10 --random-timeout 30 "$d/test.cpp" tests/random/data-structure-expansion.cpp
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --jobs 1 --random-runs 5 --random-timeout 30 "$d/test.cpp" tests/random/data-structure-expansion.cpp
python3 scripts/plan_verification.py --event-name pull_request --base "$base" --head HEAD --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/pstree --plan $w/plan.json"
python3 scripts/audit_verify_limits.py --report .verification/pstree/current.json --problem-repo "$problems" --output "$w/audit"
```
