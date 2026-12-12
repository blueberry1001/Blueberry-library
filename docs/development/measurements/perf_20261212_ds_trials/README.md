# データ構造の追加実験（2026-12-12）

このブランチは比較資料専用。ライブラリ・既存PR・CIへの変更はない。試作の差分は再現用であり、測定だけで正しさや採用を保証しない。

基準は main `44daf967395dba1632ad1a25769c32746b4992ac`、Beats の追加案は #98 `4dd25880187ce9ec63ba2deb84b53f9376a3ce65` からの差分。GCC 14.2.0、Clang 19.1.7、`-std=gnu++20 -O2 -DNDEBUG`、共有 Xeon Platinum 8573C。全体時間は既存の verify で入出力・構築・操作を含む。ばらつきの大きな探索なので経過時間と CPU 時間を分けた。以下はいずれも CPU 時間。

- **Segment Tree Beats** は GCC の代表5入力で各3回。max_random_00 は main 934.69 → #98 353.43 ms と短縮。そこから変更のないノードを番兵で識別する dirty 案は random2_00 612.17 → 706.59 ms。2N 配置にする pre 案は issue_1369_log2_03 463.30 → 556.74 ms。64バイト整列 align、番兵も併用する both、極値更新を分岐させる cmp も全体で安定しなかった。すべて公式出力とバイト照合。追加案は見送った。
- **Binary Trie** は既存の経路をたどるループと新規ノードを作るループを分離した。Set Xor-Min の全12入力と合成3条件を比較し、うち公式5入力を計5回。合計の候補/旧版のペア比の中央値は GCC・Clang とも 1.003。挿入中心は 0.864 / 0.958 だが検索中心は 1.040 / 1.073 となり見送った。公式入出力は SHA-256 で照合。
- **PersistentSegmentTree** は、同じ側に収まる区間で片方の子だけをたどる split 案を試した。Rectangle Sum の max_random_00 は2回目の調査で GCC のペア比中央値が 1.057。区間を左右に分割した後、左の接尾部と右の接頭部を別々に探索する edge 案を次に調べた。予熱1組後6組の3入力合計で、GCC 3083.179 → 2516.423 ms、Clang 2798.919 → 2412.750 ms。分布を増やした検証に回した。この段階は SHA-256 照合で、公式チェッカー未実行。
- **DynamicFenwickTree** は符号付き整数の加算で子の高さに変化がなければ祖先での再計算を減らす案。既存の random テストを GCC と Clang で1シード確認した段階で、速度未測定のため採用していない。

## 復元と再集計

リポジトリ直下で実行する。#98 のコミットと Library Checker problems `6a94d97d96c5857de0c4b2a96ff85b49062ce9d3` を使う。prepare.sh.txt は git show と patch を用いて一時ディレクトリ内にヘッダとドライバを復元する。追加案の差分は各基準から独立して適用する。

```sh
d=$PWD/docs/development/measurements/perf_20261212_ds_trials
acl=$PWD/.deps/ac-library
export LC=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
w=$(mktemp -d)
bash "$d/prepare.sh.txt" "$w"
python3 "$d/check.py.txt"
```

Beats の raw ファイルは検証した順に、各版の（経過時間 ms、CPU 時間 ms）の配列。その他の CSV は反復ごとの計測。集計の出力はファイル、コンパイラ、入力、候補、旧版と候補の中央値 ms、各組の時間比の中央値、短縮回数、組数の順。

### Beats

```sh
python3 "$LC/generate.py" "$LC/data_structure/range_chmin_chmax_add_range_sum/info.toml"
(
  cd "$w/beats"
  for v in base pr align dirty both pre cmp
  do
    g++ -std=gnu++20 -DNDEBUG -O2 -I"$v" verify.cpp -o "$v.exe"
  done
  taskset -c 1 python3 "$d/beats/driver.py.txt" - 3 base pr align dirty both
  taskset -c 1 python3 "$d/beats/driver.py.txt" max_random_00,random2_00,issue_1369_log2_03,small_absolute_values_01 3 pr pre cmp
)
```

### Binary Trie

```sh
(
  cd "$w/trie"
  bash "$d/trie/gen.sh.txt"
  for c in g++ clang++
  do
    for v in base split
    do
      "$c" -std=gnu++20 -O2 -DNDEBUG -I"$v" driver.cpp -o "$v/$c"
    done
  done
  taskset -c 1 python3 measure.py
  taskset -c 1 python3 extension.py
  cat run.csv > all.csv
  tail -n +2 extension.csv >> all.csv
)
```

### PersistentSegmentTree

`official.csv` と `quiet.csv` はそれぞれ3組。前者は代表入力以外でも GCC の split を実行した。quiet でも他プロセスが動作していた。別の `repeat.csv` は3版を比較し、反復0は予熱。base と split の補助ベンチのログの列は N、分岐履歴の有無、分布、チェックサム、構築と更新の経過時間、検索の経過時間、検索の CPU 時間（ms）。

```sh
python3 "$LC/generate.py" "$LC/data_structure/point_set_range_composite/info.toml"
(
  cd "$w/pst"
  bash "$d/pst/gen.sh.txt"
  for c in g++ clang++
  do
    for v in base split edge
    do
      for file in persistent-*.cpp
      do
        "$c" -std=gnu++20 -DNDEBUG -O2 -I"$v" -I"$acl" "$file" -o "$v/$c-${file%.cpp}"
      done
      "$c" -std=gnu++20 -O2 -I"$v" -x c++ "$d/pst/test.cpp.txt" -o "$v/test"
      "$v/test" 20261212
      "$c" -std=gnu++20 -O2 -DNDEBUG -I"$v" -x c++ "$d/pst/bench.cpp.txt" -o "$v/$c-bench"
    done
    for v in base split split base base split
    do
      taskset -c 0 "$v/$c-bench" >> "$v-$c.log"
    done
  done
  taskset -c 0 python3 "$d/pst/official.py.txt"
  taskset -c 0 python3 "$d/pst/quiet.py.txt"
  taskset -c 2 python3 "$d/pst/repeat.py.txt"
)
```

### DynamicFenwickTree

```sh
mkdir -p "$w/bit"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry | tar -x -C "$w/bit"
patch -p1 -d "$w/bit" < "$d/dynamic-fenwick.patch.txt"
for c in g++ clang++
do
  "$c" -std=gnu++20 -O0 -Wall -Wextra -Wshadow -Werror -I"$w/bit" -I"$acl" tests/random/dynamic-fenwick-tree.cpp -o "$w/bit/test"
  "$w/bit/test" 20261212
done
```
