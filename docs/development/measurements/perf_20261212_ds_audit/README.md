# データ構造の計測資料の再現性検査（2026-12-12）

比較資料を各 PR の固定コミットから取り出し、集計と再実行を分けて検査しました。このブランチには検査用のファイルだけを置き、PR の先端は維持しています。

| 対象 | 調査した版 | 検査した記録 | 追加で再実行した条件 |
|---|---|---|---|
| [#104 重み付き Wavelet Matrix](https://github.com/blueberry1001/Blueberry-library/pull/104) | [b34ec2f](https://github.com/blueberry1001/Blueberry-library/tree/b34ec2fc7a2f6913e98196a6761d02b87de5c0fa/docs/development/measurements/perf_20261212_wwm) | 8 CSV、3490データ行、README 表13行 | 29条件 × 3版 × 2コンパイラで1組、7条件 × 2版 × 2コンパイラで2組。合計230行のハッシュが一致 |
| [#112 OfflineFenwickTree2D](https://github.com/blueberry1001/Blueberry-library/pull/112) | [4523a6e](https://github.com/blueberry1001/Blueberry-library/tree/4523a6e16f2a3b36f287cbf76b5e1ab2e445396d/docs/development/measurements/perf_20261212_offline2d) | 14 CSV、1470データ行、README 表18行 | 50条件 × 2コンパイラで2組。各組で main と head のハッシュを照合し、200件すべてが保存値と一致 |

## 公開値の検査

Python 3.10 以上の標準ライブラリで動作します。リポジトリ直下から、対象コミットを取得済みの状態で実行します。作業ツリーのヘッダは使いません。

```sh
set -eu
d=docs/development/measurements/perf_20261212_ds_audit
w=$(mktemp -d)
mkdir "$w/pr104" "$w/pr112"
git archive b34ec2fc7a2f6913e98196a6761d02b87de5c0fa docs/development/measurements/perf_20261212_wwm | tar -x -C "$w/pr104"
git archive 4523a6e16f2a3b36f287cbf76b5e1ab2e445396d docs/development/measurements/perf_20261212_offline2d | tar -x -C "$w/pr112"
python3 "$d/check104.py.txt" "$w/pr104"
python3 "$d/check112.py.txt" "$w/pr112"
```

- #104 は各ケースで実行順と回数、構築＋操作の合計、ハッシュ、README の中央値・範囲・勝ち数・RSS を照合しました。公式入力5件×24組の最大 RSS は全120組で低下しています。PR 本文の4行も別途照合し、表示の丸め幅を超える差はありませんでした。
- #112 は各行の測定回数・最小・最大・中央値、全バージョンの存在、コンパイラ間のハッシュ、公式入力の計時組数、README の2表を照合しました。元の summary.py.txt 単体では、ある条件の head が全件失われていても集計が完了します。保存済み CSV にはこの欠損がなく、上記の検査では欠損を検出します。
- #104 は公式 example_00、#112 は example_00 と small_01 を照合しました。今回の追加検査では公式の大規模入力全体の再計時は行っていません。再現性の対象は入力・ハッシュと既報値の算出です。同じ所要時間を保証しません。

## 再測定上の注意

- 本計測は各 PR の README に従い、GCC 14.2 と Clang 19.1.7 を使用しました。#104 の公式計測スクリプトは同じコミットの perf_20261212_ds に依存するため、再実行時は比較資料以外のファイルも含めて対象コミットを展開してください。5組の出力名は手順では official5.csv、保存名は official.csv です。
- [#104 の不採用案とドライバの復元](reproduce104.md) に、元の比較に使った2ヘッダと計測コードの差分を用意しました。記録名 direct に対応する試作名は single です。手順から復元した3ファイルの SHA-256 が元と一致し、両コンパイラで12組ずつ計72行を実行して全ハッシュが一致しました。この試作は更新を含めた負荷に回帰があり、ライブラリには採用しません。
