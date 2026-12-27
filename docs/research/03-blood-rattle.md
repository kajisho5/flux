# R07b Blood と Rattle から採るべきもの

2026-12-27 JST。追加2言語、関連計測リポジトリ1件。固定したスナップショットの一次資料と実装抜粋を確認。ビルド、証明の再実行、性能の追試は行っていない。

| 対象 | 固定した版 | 読み取れること | FLUXで独立に測る量 |
|---|---|---|---|
| [Blood](https://github.com/anomalyco/blood/blob/7728f97f66f0b3bb87e0ff3a3d57cf7d9932e120/README.md#L19-L33) | dev 7728f97f66f0 | 作者は自プロジェクト約360万行でコンパイラの関数1行を修正後、チェック約0.2秒と報告。開発初期で所有権検査に既知の制約もある | 編集から診断までの時間 |
| [Rattle](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/README.md#L3-L14) | main 3237c1496bb7 | Rust比10倍のデバッグビルドと、差分ビルドで編集からバイナリまで100 ms未満は設計目標。保守されていない研究プレビュー | コールドビルド、差分ビルド、証明確認の時間 |
| [blood-benchmarks](https://github.com/anomalyco/blood-benchmarks/blob/0e90979cd3e180ba52350dc0aea21c9154237f90/README.md#L3-L9) | main 0e90979cd3e1 | 表示記録は0.0.17、[固定ファイル](https://github.com/anomalyco/blood-benchmarks/blob/0e90979cd3e180ba52350dc0aea21c9154237f90/.blood-version)は0.0.19。共有VMの探索的な結果で、887行中564行にノイズ表示 | アプリ全体の処理時間、出力一致、ばらつき |

この3つの値から実行速度の順位は作れない。上記は作者の報告・目標であり、同一環境での比較値は未取得。

## Blood の比較器を追う

[コンパイラの構成](https://github.com/anomalyco/blood/blob/7728f97f66f0b3bb87e0ff3a3d57cf7d9932e120/compiler/README.md)には問い合わせとストアの分離がある。今回実装を追ったのは [verify](https://github.com/anomalyco/blood/blob/7728f97f66f0b3bb87e0ff3a3d57cf7d9932e120/pkg/verify/README.md#L69-L75) の差分テストであり、コンパイラのキャッシュの正しさは未確認。

1. [check_compare](https://github.com/anomalyco/blood/blob/7728f97f66f0b3bb87e0ff3a3d57cf7d9932e120/pkg/verify/compare.blood#L16-L64) は試行ごとに一つの入力を作り、判定対象で高速版と基準版を比較する。通過した場合はサンプル数を返し、不一致では反例と再生情報を組み立てる。縮小の予算切れも区別する。
2. [試行の終端](https://github.com/anomalyco/blood/blob/7728f97f66f0b3bb87e0ff3a3d57cf7d9932e120/pkg/verify/pbt.blood#L563-L575) は全件棄却と試行なしを区別する。どちらも比較成功へ進めない。
3. FLUXでは単発入力に加え、初期状態と編集列を反例の単位とする。直前の更新を省略した影響が数回後に現れるからだ。サンプル合格と全数確認を混ぜない。

[比較手順](https://github.com/anomalyco/blood-benchmarks/blob/0e90979cd3e180ba52350dc0aea21c9154237f90/METHODOLOGY.md)は同一アルゴリズム、安全な慣用実装、検査省略を区別する。[シェル入口](https://github.com/anomalyco/blood-benchmarks/blob/0e90979cd3e180ba52350dc0aea21c9154237f90/harness/run.sh#L1-L22)は計測器の存在を調べ、ハードウェア、負荷上限、ロック、JSONの指定を渡す。この入口だけで出力一致や全ケースの試行回数が保証されるとは判断できない。FLUXでは各計測記録に対象の版と検査結果を直接添える。

## Rattle の参照仕様を追う

- [意味論の範囲](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/README.md#L24-L40)はMIRを起点とし、ソースからMIRへの変換は信頼する。[未解決項目](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/README.md#L79-L90)にはFFI、資源制約、対象環境が挙がる。C関数の宣言を検査済みの事実として扱えない。
- [zlibの参照デコーダ](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/rattle/examples/zlib/format/src/zlib.rt#L4-L30)はヘッダー、展開、末尾検査を短く記述。辞書や後続バイトなどの扱いも明示する。[高速版の契約](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/rattle/examples/zlib/zip/src/lib.rt#L43-L63)は成功時の出力範囲と、形式不正・容量不足の条件を分ける。容量不足の契約は不正入力でそのエラーを返す余地がある。
- [解説の3実装](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/rattle/examples/zlib/README.md#L110-L146)のように、参照仕様を共通にすれば実装を交換できる。FLUXでも高速版の出力、失敗、保持状態、次の操作での振る舞いまで比較する。検査対象外のホストが正しく変更を通知することなど、信頼する仮定も書く。

## 採否

比較手順と契約の考え方を採用候補にする。どちらの言語にも依存しない。ライセンスは[BloodのREADME](https://github.com/anomalyco/blood/blob/7728f97f66f0b3bb87e0ff3a3d57cf7d9932e120/README.md#L238-L242)でMIT表記、[RattleのREADME](https://github.com/anthropics/rattle/blob/3237c1496bb7566637d2bacf51c67d8c984d4e56/README.md#L107-L111)で個別例外付きApache-2.0表記を確認。コードの取り込みなし。両者を速度ランキングの根拠に使わない。

**FLUXで残る問い**　アプリの設定が変わったとき、実行前に「この部分の結果を保持してよい」という判定を自動で作り、判定費用も含めて得をするか。両言語の調査部分だけでは新規性は判定できない。
