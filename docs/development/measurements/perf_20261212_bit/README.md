# Fenwick Tree の単独加算と配列配置（2026-12-12）

[#98](https://github.com/blueberry1001/Blueberry-library/pull/98) の更新を独立に調べた。テスト条件によって変わるため、比較先を4種類に分けた。
`main` は開始時の 44daf967395dba1632ad1a25769c32746b4992ac、`pr98` は 4dd25880187ce9ec63ba2deb84b53f9376a3ce65。
`restore` は #98 の add のループだけを main の1始まりに戻したもの。構築・prefix_sum・get などは #98 と同じ。
`head` は 13c19b03987ca4be681c4585f6c90154fbe276dc のヘッダ。

## 実装と互換性

- add では親に進むと下位ビットが1で揃い、特定の間隔にある要素が繰り返し更新される。算術型で4096要素ごとに1要素の空きを加え、同じキャッシュセットにアクセスが集中しにくくした。物理位置は `i + i / 4096`、余分な容量は最大で ⌊N/4096⌋ 要素。N=1,000,003 の long long で1952バイト分となる。実際のキャッシュミス数は計測していない。
- 公開型、半開区間、演算順序、時間計算量は維持した。ユーザー定義型では空きを設けず、入力ベクタから構築する場合に要素の既定構築や代入を追加で要求しない。更新ループの添字は std::size_t で扱う。
- 4096は2の冪なので、ブロック外に親を持つのは末尾の1要素だけ。構築ではブロック内を順番に合算し、次に末尾を対応する親へ足す。不完全な最後のブロックだけ親の存在を各回で判定する。
- lower_bound は探索幅が4096未満になった時点の論理位置が4096の倍数。残りの移動の合計は4095以下なので、そのブロック内の参照位置の補正を一度だけ求めればよい。
- [境界テスト](test.cpp)で空列、ブロック境界の前後、1,048,577要素、負の更新、非負配列の lower_bound、非デフォルト構築・ムーブ不可・代入不可の独自型の演算順序を照合する。double の prefix は #98 の順で計算した結果とビット単位で照合する。

## 測定方法

Xeon Platinum 8573C、Debian 13 の共有 VM。CPU 2 固定。別コアで検証を実行している時間帯があり、ホストの負荷も変動する。
[GCC 14.2](g++.csv)・[Clang 19.1.7](clang++.csv) の `-std=gnu++20 -O2 -DNDEBUG` は Q=30万、1回暖機後12回。
[追加の GCC](native-g++.csv) と [追加の Clang](native-clang++.csv) ではさらに `-march=native` を使い Q=20万、1回暖機後4回。Q が違うのでフラグ間の時間は直接比較しない。
4版をそれぞれ個別にコンパイルして実行し、4組ごとに順番をシャッフルして巡回した。
乱数は std::mt19937 の seed 4512 で暖機し、本計測は 4513 から1ずつ増やした。
N は31、4096、200003、524288、1000003。各 N で long long 16条件と int 3条件を比較し、計95条件。
入力生成と検査を除くプロセス CPU 時間を std::clock で測定し、ms 単位で記録した。
CSV の samples_ms は各回の値。計時後に全要素の get と操作の戻り値からハッシュを作り、全4版で一致したものを head の checksums にまとめた。

| 記号 | 操作 |
|---|---|
| random / unit | 一様な位置への一点加算。増分は順に −15〜15 の整数と定数1 |
| first16 / nearby | 先頭の16点、中央付近の16点への集中加算 |
| first / last / both_ends | 先頭だけ、末尾だけ、両端から疑似乱数で選ぶ加算 |
| ascending / descending | 先頭から昇順、末尾から降順に巡回する加算 |
| stride / skew | 4093刻みの加算、99%を先頭16点に寄せた加算 |
| mixed | 加算と区間和を約半々で混ぜる |
| sum / get / lower_bound | 区間和、各点の取得、非負列での累積和の下限探索 |
| build | 配列構築と prefix 1回を floor(4Q/N)+1回繰り返す |

[初期候補のログ](earlier.csv) には eec56ff705e3ecafde5538867e7e4088e07b6777 での両端更新と下限探索を抜粋した。GCC で N=1,000,003 の両端更新、Clang で N=200,003 の下限探索に回帰があり、更新時のサイズ別分岐を外し、下限探索のブロック内補正を1回にまとめた。

## 結果と残る回帰

既報の測定プログラム自体は入手していない。今回の手元の負荷では main 比で #98 の加算が遅くなる条件と、速くなる条件の両方を確認した。
GCC の N=524288、4093刻みの加算で #98 は main 比15.5%増。Clang の N=1000003、同じ刻みで18.4%増だった。
Clang の CPU 2 の計測では一部の時間が平常時の3倍以上になったため、同じコード・同じ手順で [CPU 0 でも12回](cpu0-clang.csv) 測り直した。
この追試での増加幅は13.9%だった。

以下は long long、Q=30万、CPU 時間の中央値（ms）。Clang は CPU 0 での追試の値。

| コンパイラ | N | 操作 | main | #98 | add だけ戻す | 今回 |
|---|---:|---|---:|---:|---:|---:|
| GCC | 200003 | 先頭16点 | 7.436 | 6.135 | 7.516 | 5.468 |
| GCC | 524288 | 4093刻み | 7.452 | 8.604 | 7.506 | 5.860 |
| GCC | 1000003 | 一様加算 | 10.706 | 12.066 | 10.902 | 6.807 |
| GCC | 1000003 | 混合 | 13.027 | 13.507 | 13.705 | 9.730 |
| Clang | 200003 | 先頭16点 | 8.951 | 7.108 | 8.971 | 5.838 |
| Clang | 1000003 | 4093刻み | 9.000 | 10.247 | 9.319 | 7.208 |
| Clang | 1000003 | 一様加算 | 10.950 | 12.443 | 10.727 | 7.125 |
| Clang | 1000003 | 混合 | 12.021 | 11.607 | 12.409 | 10.345 |

add だけ戻すと大きな配列の一様加算と一部の固定間隔で回帰が減る一方、先頭16点への加算では #98 の短縮分をほぼ失う。
今回の配置は大きな配列の一様加算で両コンパイラとも #98 より12組すべてで短縮した。
`#98` に対し、95条件中で中央値が小さくなったのは GCC 64条件、Clang の追試81条件。条件の数で実際の問題の負荷比率は表せない。

- GCC では N=4096 の先頭だけへの加算が #98 の 2.485 → 3.040 ms（+22.4%）、main は 3.361 ms。N=31 の降順も #98 の 0.542 → 0.653 ms（+20.4%）、main は 0.698 ms。
- Clang 追試では N=1000003 で両端だけへの加算が #98 の 3.438 → 4.165 ms（+21.1%）、main は 4.299 ms。全12組で #98 の方が短かった。
- 最初の4回の native 計測は GCC の N=4096 の先頭16点で +30.6% など大きく変動した。head の値は 6.542、5.665、2.846、2.907 ms。4回の中央値だけでは判断せず、同じ Q で [GCC CPU 2](recheck-g++.csv) と [Clang CPU 0](recheck-clang++.csv) を各12回追試した。このとき GCC の N=4096、先頭16点は 3.333 → 2.856 ms で、最初の悪化は再現しなかった。N=1000003 の一様加算は GCC 8.337 → 4.867、Clang 8.907 → 4.688 ms。逆に GCC の N=31 昇順は +23.6%、Clang の N=31 固定間隔は +16.5% といった回帰が残る。

## 公式ケースの入出力込みの測定

[GCC 12組のログ](official.csv)。各版を1回暖機後、先行版を巡回させた。各回の出力を公式解答とバイト単位で比較した。
既存の verify のソースをそのまま使い、ACL だけは同じ入出力処理で N 回の add によって初期化した。
CPU 時間の中央値を示す。実時間と最大 RSS は各 CSV に併記した。

| ドライバ | ケース | #98 | 今回 | ACL |
|---|---|---:|---:|---:|
| Point Add Range Sum | max_random_00 | 123.456 | 123.376 | 130.874 |
| Point Add Range Sum | max_random_01 | 125.501 | 121.329 | 127.672 |
| Point Add Rectangle Sum | max_random_00 | 238.997 | 240.125 | 対象外 |
| Point Add Rectangle Sum | xy_concentrate_00 | 150.733 | 149.544 | 対象外 |

入出力込みの差は小さく、ばらつきの範囲が重なる。ACL への一貫した優位は断定できない。
#104 の重み付き Wavelet Matrix と今回のヘッダを組み合わせた場合、xy_concentrate_00 の12組の中央値は #104 の 153.435 → 161.673 ms。
そこで [CPU 0 で改めて各24組](combined.csv) を交互に測り、同ケースで 153.698 → 152.214 ms、max_random_00 で 255.774 → 256.993 ms。いずれも出力は一致した。2ヘッダの組み合わせはローカルの計測だけで、ブランチ同士のマージは行っていない。

## 再現

リポジトリ直下で実行する。CPU番号は手元に合わせる。ACL は .deps/ac-library に 864245a00b00dd008d1abfdc239618fdb7d139da を使用。
Library Checker 問題リポジトリは 6a94d97d96c5857de0c4b2a96ff85b49062ce9d3。
結合時の確認には [#104](https://github.com/blueberry1001/Blueberry-library/pull/104) のヘッダを使用した。

```sh
set -eu
d=docs/development/measurements/perf_20261212_bit
w=$(mktemp -d)
mkdir "$w/main" "$w/pr98" "$w/pr104"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry | tar -x -C "$w/main"
git archive 4dd25880187ce9ec63ba2deb84b53f9376a3ce65 blueberry | tar -x -C "$w/pr98"
git archive b34ec2fc7a2f6913e98196a6761d02b87de5c0fa blueberry | tar -x -C "$w/pr104"
for c in g++ clang++; do
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" "$w/pr98" 12 300000 > "$w/raw.csv"
  python3 "$d/summary.py.txt" "$w/raw.csv" > "$w/$c.csv"
  taskset -c 2 python3 "$d/run.py.txt" "$c" "$w/main" "$w/pr98" 4 200000 -march=native > "$w/raw.csv"
  python3 "$d/summary.py.txt" "$w/raw.csv" > "$w/native-$c.csv"
  cpu=2
  if [ "$c" = clang++ ]; then cpu=0; fi
  taskset -c "$cpu" python3 "$d/run.py.txt" "$c" "$w/main" "$w/pr98" 12 200000 -march=native > "$w/raw.csv"
  python3 "$d/summary.py.txt" "$w/raw.csv" > "$w/recheck-$c.csv"
  for std in gnu++20 gnu++23; do
    "$c" -std="$std" -I. -O2 -Wall -Wextra -Werror -Wshadow "$d/test.cpp" -o "$w/test"
    "$w/test"
    python3 scripts/check_cpp.py random --compiler "$c" --standard "$std" --random-runs 5 --random-timeout 20 \
      docs/development/measurements/perf_20261212_ds/tests/perf_20261212_ds_fenwick.cpp \
      docs/development/measurements/perf_20261212_ds/tests/perf_20261212_ds_weighted.cpp \
      tests/random/weighted-wavelet-matrix.cpp
  done
done
taskset -c 0 python3 "$d/run.py.txt" clang++ "$w/main" "$w/pr98" 12 300000 > "$w/raw.csv"
python3 "$d/summary.py.txt" "$w/raw.csv" > "$w/cpu0-clang.csv"
CXXFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=all" \
  python3 scripts/check_cpp.py random --compiler clang++ --standard gnu++23 --random-runs 5 --random-timeout 20 \
    "$d/test.cpp" docs/development/measurements/perf_20261212_ds/tests/perf_20261212_ds_fenwick.cpp \
    docs/development/measurements/perf_20261212_ds/tests/perf_20261212_ds_weighted.cpp tests/random/weighted-wavelet-matrix.cpp
python3 scripts/plan_verification.py --base 4dd25880187ce9ec63ba2deb84b53f9376a3ce65 --head HEAD \
  --event-name pull_request --output "$w/plan.json"
make verify VERIFY_REPEATS=1 VERIFY_PATHS="--output .verification/bitr2 --plan $w/plan.json"
problems=${XDG_CACHE_HOME:-$HOME/.cache}/online-judge-tools/library-checker-problems
taskset -c 2 python3 "$d/official.py.txt" g++ "$w/pr98" "$w/pr104" "$problems" 12 > "$w/official.csv"
taskset -c 0 python3 "$d/official.py.txt" g++ "$w/pr98" "$w/pr104" "$problems" 24 --combined-only > "$w/combined.csv"
```
