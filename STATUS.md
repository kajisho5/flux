# 現在地と再開手順

2026-12-27 JST ・ Phase 0 ・ 次の担当は **R11（未着手）**。作業中の変更はありません。

## 最初の5分

1. [共通指示](AGENTS.md) と [直近の記録](LOG.md) を読む。新規なら git clone https://github.com/kajisho5/flux.git で取得し、flux に移動する。既存の作業ツリーでは未保存の変更を保全する。
2. ルートで python3 research/check_repo.py を実行する。25件のID、相対リンク、有限モデルの出力を確認できる。
3. [仮説H1](docs/research/05-hypothesis.md) の例と [比較実験](docs/research/06-evaluation.md) の対照B2を読む。課題はラベル表が遅延生成した設定ペア表より有利になる条件の特定。

## 作業一覧

| ID | 状態 | 成果物・完了条件 |
|---|---|---|
| R00 | 完了 | [調査設計](docs/research/protocol.md) |
| R01–R07 | A完了 | [13件](docs/research/01-foundations.md) と [12件](docs/research/02-execution.md) の一次資料。全件のコード監査や追試ではない |
| R07b | 限定コード調査済み | [Blood・Rattleと計測スイート](docs/research/03-blood-rattle.md) |
| R08–R09 | 初回照合済み | [GEGL、libvips、関連分野](docs/research/04-neighbors.md) |
| R10 | 初稿・有限モデル照合済み | [検査出力](research/model-output.txt)。速度は未測定 |
| R11 | 次 | docs/research/07-counterexamples.md に下記の結果を保存 |
| R12 | 未着手 | 続行する候補について全処理との状態遷移・出力比較を実装 |
| R13 | 未着手 | 事前設計の比較を実行し、原データと不利な結果を含め記録 |

## R11 の完了条件

- [既存調査](docs/research/04-neighbors.md) とTANEの分割積を起点に、同じ仕組みを既に実装した例を検索。検索語、URL、対象の版、読んだ範囲、重なる点と差を記録する。
- K=16で2設定だけを往復する負例と、全設定を巡回する例について、ペア表の遅延版・設定ごとのラベル・値集合の構築と保持費用を比較する。速度を実測前に断定しない。
- 画像以外の分類規則切替にも適用できる条件と破綻例を1件ずつ示す。H1の続行、既存技術の再利用、棄却のどれを推すか理由を書く。結果に応じてR12を更新する。

## 未決

言語かライブラリか、実装言語、名称、ライセンス、AIの役割、性能目標は未決。公開リリースなし。会話やローカル環境への依存なし。
