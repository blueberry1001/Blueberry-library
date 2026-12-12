# #104 の比較資料と不採用案の再現

#104 の `rejected.csv` は試作時の `gcc-single.csv` と `clang-single.csv` から、N=Q=100000、`min`、gap=1000、加算率100%の行を抜き出した。試作名は `single`、表の版名は `direct`。コンパイラ名の付与と `head` から `direct` への読み替えを含め、保存した72行とバイト単位で一致した。

この試作では高さ1のときだけ入力の重みを直接読み、各段の0側を非公開の Fenwick Tree コンストラクタに渡す。対象の入力は101種類で高さ7のため、高さ1の分岐は通らない。入力から直接読む版は非 const 左辺値からだけ代入できる重みで使えず、更新を含む合計時間にも回帰があった。パッチは当時の測定条件を確認するための資料である。

## CSV と README の検査

リポジトリ直下から実行する。最初に `extras` に本資料のディレクトリの絶対パスを指定する。Git の履歴に下記3コミットが必要。検査は Python 3.10 以上の標準ライブラリで完結する。

```sh
set -eu
extras="$PWD/docs/development/measurements/perf_20261212_ds_audit"
work=$(mktemp -d /tmp/wwm104.XXXXXXXX)
d=docs/development/measurements/perf_20261212_wwm
git archive b34ec2fc7a2f6913e98196a6761d02b87de5c0fa "$d" | tar -x -C "$work"
python3 "$extras/check104.py.txt" "$work"
```

8個のCSVで条件・版・反復順を検査し、構築と操作の合計、チェックサム、READMEの表13行、公式入力24組×5のRSSを照合する。小数第3位で表示した時間は丸め幅0.0005 msまで許容する。入力と期待出力のバイト比較には公式ケースの再実行が必要。

## 不採用案の再測定

上のシェルで続けて実行する。Linux、GCC、Clang が必要。CPU番号2は元の測定環境に合わせた。パッチは一時ディレクトリ内の複製にのみ適用する。`patch.txt` は #98 の2ヘッダ、`bench.patch.txt` は #104 の計測用ソースをそれぞれ試作時の状態に戻す。後者は二値入力の境界生成と計時外の追加検査を試作時に合わせる。今回の条件は全操作が加算で、値域照会用の境界は生成しない。

```sh
mkdir "$work/main" "$work/pr98" "$work/single" "$work/driver"
git archive 44daf967395dba1632ad1a25769c32746b4992ac blueberry | tar -x -C "$work/main"
git archive 4dd25880187ce9ec63ba2deb84b53f9376a3ce65 blueberry | tar -x -C "$work/pr98"
cp -R "$work/pr98/blueberry" "$work/single/"
cp "$work/$d/bench.cpp" "$work/$d/run.py.txt" "$work/driver/"
git -C "$work/single" apply --check "$extras/patch.txt"
git -C "$work/single" apply "$extras/patch.txt"
git -C "$work/driver" apply "$extras/bench.patch.txt"
taskset -c 2 python3 - "$work" > "$work/rejected-repeat.csv" <<'PY'
import contextlib, csv, io, runpy, sys
from pathlib import Path

work = Path(sys.argv[1])
driver = runpy.run_path(str(work / "driver/run.py.txt"))
driver["cases"][:] = [(100000, 100000, "min", 1000, 100)]
out = csv.writer(sys.stdout, lineterminator="\n")
out.writerow(["compiler", "version", "run", "build_ms", "ops_ms", "total_ms", "checksum"])
for compiler, label in [("g++", "gcc"), ("clang++", "clang")]:
    data = io.StringIO()
    tmp = work / label
    tmp.mkdir()
    with contextlib.redirect_stdout(data):
        driver["run"](compiler, 12, [work / k for k in ("main", "pr98", "single")], tmp)
    for r in csv.DictReader(io.StringIO(data.getvalue())):
        if r["checksum"] != "426133773696778647":
            raise ValueError(r)
        version = "direct" if r["version"] == "head" else r["version"]
        out.writerow([label, version, r["run"], r["build_ms"], r["ops_ms"], r["total_ms"], r["checksum"]])
PY
```

各版1回暖機後に実行順を巡回・反転して12回ずつ計測する。再測定した時間は環境や負荷によって変動する。出力先は `$work/rejected-repeat.csv`。

| 復元ファイル | SHA-256 |
|---|---|
| `fenwick-tree.hpp` | `7b347d7a9734651dfd6beb0d669f97017a00f8f460531522f31a1a864b2abddf` |
| `weighted-wavelet-matrix.hpp` | `3f88a160dbcebe67640263c1a31a2144638f8e593bd292e8a26a666c22a8615b` |
| `bench.cpp` | `6b2bfcd744dca97e1dc88efb1501521ad315e148d0752e82180052d156117c99` |
