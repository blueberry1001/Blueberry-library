# PersistentArray の4分木化

比較元は main の `44daf967395dba1632ad1a25769c32746b4992ac`（#97 の2点同時更新を含む）。変更実装は `9bf69cb299bdc2f6af8020754dd9673d185fbf95`。変更したライブラリは persistent-array.hpp のみ。公開 API、版番号、計算量、対応する長さは従来通り。ACL には任意の過去版からオンラインで分岐できる配列や DSU がないため、同じ verify コードで旧実装と比較した。

## 用途と実装

- [Persistent Queue](https://judge.yosupo.jp/problem/persistent_queue) の既存の `persistent-array.test.cpp` では、各状態を配列の版と左右端で表す。末尾の追加で一点代入して新しい版を作り、先頭の削除では読み取り後に左端を進める。操作数 Q が長さの上限になるので再配置も巻き戻しも要らない。分岐後に同じ位置へ違う値を書いても互いに干渉しない。1操作 O(log Q)。専用の永続キューとの速度差は測っていない。
- [Persistent Unionfind](https://judge.yosupo.jp/problem/persistent_unionfind) の `online-persistent-unionfind.test.cpp` は過去版での連結判定と併合をオンライン処理する。全操作の先読みは不要。親と成分サイズを格納した配列の2点を更新するとき、同じ子へ進む間は共通経路を1回だけ複製する。
- 各段で添字の2ビットを読む。内部ノードは子の添字4個で、葉だけに T を保持する。葉の番号は1から始め、0は未確保の区間を示す。初期配列では連続する最大4個の子を下からまとめる。N=1 なら根が葉で、N=0 では更新・読み取りを行わない。長さ指定の N=INT_MAX でも32ビット int なら最大シフトは30。2点更新は異なる添字だけを渡すため高さ0より前に必ず分岐する。
- 配列から構築する場合、旧版は内部ノードと葉の両方に T を置き、番兵を含め 2N 個の T を持っていた。今回は葉の領域を 2N 個分予約し、最初の N 個のみ構築する。以後の N 回の更新で葉の再確保を避ける。読み取り専用ならこの予備領域は使わない。長さを与えて一様初期化する場合には予約しない。

## 全体処理の比較

Debian 13、Xeon Platinum 8573C 共有環境、CPU 2 固定、GCC 14.2.0 / Clang 19.1.7、`-std=gnu++20 -O2 -DNDEBUG`。問題別に各14入力をすべて使用。各入力で両版を1度ずつ予熱し、順番を交互にして8組実行。プロセスの起動、全入出力、初期構築、全操作と終了を含む CPU 時間（wait4 の user + system）を測った。入力と実行結果は予熱を含めて公式 hash.json と SHA-256 を照合した。照合とコンパイルは計測外。版別に同じ反復番号の各入力を合計した値の中央値 [最小–最大]、単位 ms。入力の中央値の和とは異なる。

|問題|コンパイラ|main|変更後|短縮率|
|---|---|---:|---:|---:|
|Persistent Queue|GCC|1950.0805 [1918.813–1993.551]|1533.9545 [1509.623–1591.816]|21.34%|
|Persistent Queue|Clang|2030.8595 [1998.285–2124.730]|1545.724 [1525.426–1569.424]|23.89%|
|Persistent Unionfind|GCC|1820.0015 [1785.631–1876.224]|1017.9775 [980.550–1065.367]|44.07%|
|Persistent Unionfind|Clang|1923.5135 [1881.155–1992.865]|1014.354 [994.307–1078.723]|47.27%|
|全28入力|GCC|3764.158 [3709.610–3869.775]|2555.551 [2508.552–2645.518]|32.11%|
|全28入力|Clang|3934.7095 [3888.757–4117.595]|2551.7855 [2534.117–2648.147]|35.15%|

各行で全8組短縮。全体の経過時間の合計中央値も GCC 3803.846 → 2578.6205、Clang 3982.572 → 2574.236 ms。各反復で最大の RSS を取った中央値は Queue で GCC 107632 → 75972 KiB、Clang 107632 → 75970 KiB、Unionfind で GCC 52724 → 38304 KiB、Clang 52720 → 38304 KiB。小入力の RSS は起動時の親プロセスの影響を受ける。

- `two_stacks_killer_00` は先頭25万件の追加後に同じ版から繰り返し分岐する Q=50万の入力。GCC 167.265 → 133.0415、Clang 177.9355 → 133.5645 ms。
- `max_random_00` は N=Q=20万で、GCC 212.8495 → 114.4305、Clang 221.9875 → 111.8345 ms。初期版と最終版を交互に調べる `conchon_filliatre_tle_00` も GCC 107.411 → 74.037、Clang 115.9305 → 74.700 ms。
- 小入力の中央値では GCC の Unionfind hand が +0.014 ms、Clang の Queue example が +0.0035 ms、Unionfind example が +0.0675 ms。GCC の Queue half_rot_killer2 では8組中2組で遅かった。単発の速度は保証しない。

## 追加負荷と回帰

`bench.cpp` を CPU 2 で測定。入力生成を除き、初期構築と全操作を std::clock で測った。mt19937_64 で seed 79200 の予熱後に 79201–79210 の10組を交互順で実行し、両版のチェックサムを照合した。数値は合計時間の中央値 ms。各反復の内訳は `syn-*.csv` にある。

|条件|GCC main → 変更後|Clang main → 変更後|
|---|---:|---:|
|31要素、過去版から10万回更新と参照|18.928 → 10.6055|19.576 → 10.4405|
|200003要素の配列構築と20万回参照|27.7065 → 8.3395|24.947 → 7.142|
|同じ長さの配列構築と更新1回・参照2回|4.8035 → 1.9615|4.602 → 1.8475|
|同じ長さの配列構築と10万回更新・参照|121.075 → 47.7245|101.3915 → 46.0325|
|INT_MAX 長の一様配列、8万回分岐更新・参照|78.955 → 38.723|74.981 → 36.676|
|UF 10万回直前版に併合、同数の接続判定と代表元参照|236.405 → 94.8475|238.197 → 95.223|
|UF 10万回過去版に併合、同数の接続判定と代表元参照|111.8645 → 56.420|115.0845 → 57.660|
|UF 50万回自己併合、同数の接続判定と代表元参照|6.799 → 5.591|14.0635 → 7.3025|

**空配列の fork のみ** は50万回で GCC 2.454 → 2.646 ms（+7.82%、短縮2/10）、Clang 2.395 → 2.352 ms。fork の処理自体は変更していない。別の単独プログラムで300万回試すと GCC 15.556 → 15.292、Clang 15.370 → 15.357 ms で、差は実行ファイルによって変わった。

**メモリが増える条件** もある。65537要素の位置0を12万回更新すると合計時間は GCC 39.0135 → 33.8225、Clang 44.133 → 33.612 ms。一方、最大 RSS の中央値は GCC 28448 → 37580 KiB、Clang 28320 → 37580 KiB。int の場合、旧版は12バイトのノードを17個ずつ追加し、新版は16バイトの内部ノードを9個と葉を1個追加する。この回数では両版のノード配列が同じ容量 2^21 に達し、ノード単体の大きい新版が不利になる。vector の増設方針に依存する。

## 再現手順

リポジトリ直下で実行。Library Checker problems は `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3` を使った。初回の Unionfind 入力生成は8 MiBのスタックで失敗したため、生成時のみ128 MiBに増やしてやり直した。両問題の入力・出力のハッシュを照合済み。CPU 番号は環境に合わせる。

```sh
set -eu
base=44daf967395dba1632ad1a25769c32746b4992ac
d=docs/development/measurements/perf_20261212_parray
w=$(mktemp -d)
mkdir "$w/main"
git archive "$base" blueberry | tar -x -C "$w/main"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
for problem in persistent_queue persistent_unionfind
do
  (ulimit -s 131072 && python3 "$problems/generate.py" "$problems/data_structure/$problem/info.toml")
done
for c in g++ clang++
do
  taskset -c 2 python3 "$d/official.py.txt" "$c" "$w/main" 8 "$problems" > "$w/official-$c.csv"
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" 10 > "$w/syn-$c.csv"
  python3 "$d/report.py.txt" "$w/official-$c.csv" 8
  python3 "$d/report.py.txt" "$w/syn-$c.csv" 10 --synthetic
done
```

保存済みの CSV を再集計するには最後の2行の入力パスで `$w` を `$d` に変更する。欠損・重複・合成チェックサムの不一致はエラー。公式解答との比較は実行時に行う。合成の `uf_deep` は番号 i と i から最下位の立ったビットを引いた番号を昇順に併合する。平衡併合は下記の別ドライバの `deep` で確認した。

### 途中案と追加計測

`trials/first-*.csv` は最初の4分木案。GCC の自己併合で 6.8535 → 9.8155 ms に延びた。未確保の子なら直ちに初期値を返す案（`null`、`5554b323f39fbc9bfbb2213dcad699308af1de7a`）でこの条件は 6.9155 → 5.6395 ms に改善した。`trials/null-syn-*.csv` も保存した。

次に、配列からの構築で葉を N 個だけ予約した null 案は、N=200003 で初回の更新と2参照だけを測ると、葉の再確保により GCC 0.003 → 0.2835 ms、Clang 0.003 → 0.2485 ms となった。予約数を 2N にした最終版では GCC 0.003 → 0.003、Clang 0.003 → 0.002 ms。合成入力はすべて最終版で再測定した。公式の全体比較は null 案で測定し、どちらの公式ドライバも長さから構築するため、予約数変更後に両コンパイラで再ビルドした計4実行ファイルはそれぞれバイト一致した（`trials/binaries.txt` の grow が最終版）。初期案の時間は最終比較に混ぜていない。

`trials/standalone-*.csv` は途中3版の比較で、列 version の main は基準、head は first、null は早期リターン版。初期版との区別のためここの head だけは最終版を指さない。順序は反転と巡回で入れ替え、予熱1組と測定6組。#97 の既存 benchmark.cpp は構築・併合・接続判定を steady_clock で、fork 単独・合成ベンチは CPU 時間で測る。#97 の平衡併合と接続判定の合計中央値は GCC 401.809 → 188.177、Clang 452.924 → 189.044 ms。

```sh
for stage in null first
do
  mkdir "$w/$stage"
  git archive HEAD blueberry | tar -x -C "$w/$stage"
  patch -p1 -d "$w/$stage" < "$d/trials/null.patch.txt"
done
patch -p1 -d "$w/first" < "$d/trials/first.patch.txt"
for c in g++ clang++
do
  taskset -c 2 python3 "$d/trials/test.py.txt" "$c" "$w" > "$w/standalone-$c.csv"
done
python3 "$d/trials/report.py.txt" "$w"/standalone-*.csv
```

### 正しさ

`test.cpp` は各 4^k の前後と INT_MAX、配列からの構築、一様初期化、bool、コピー専用型、const int、過去版からの分岐を素朴実装と比較する。UF の同サイズ時の代表元、最上位桁で分岐する更新、長い共通経路を持つ2点更新も照合する。

```sh
export CPPFLAGS="-I.deps/ac-library"
oj-bundle "$d/test.cpp" -I . -I .deps/ac-library > "$w/bundle.cpp"
for c in g++ clang++
do
  for std in gnu++20 gnu++23
  do
    "$c" -std="$std" -O2 -DNDEBUG -Wall -Wextra -Werror -Wshadow "$w/bundle.cpp" -o "$w/bundle"
    "$w/bundle" 20261212
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --jobs 1 --random-runs 10 --random-timeout 30 "$d/test.cpp" tests/random/persistence-and-range-union.cpp tests/random/persistent-union-find-pair.cpp
  done
done
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --jobs 1 --random-runs 5 --random-timeout 30 "$d/test.cpp" tests/random/persistence-and-range-union.cpp tests/random/persistent-union-find-pair.cpp
python3 scripts/plan_verification.py --event-name pull_request --base "$base" --head HEAD --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/parray --plan $w/plan.json"
python3 scripts/audit_verify_limits.py --report .verification/parray/current.json --problem-repo "$problems" --output "$w/audit"
```
