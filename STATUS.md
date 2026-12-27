# 現在地と再開手順

2026-12-27 JST ・ Phase 0 ・ R13の主要比較を終了。H1採用を保留。[R14](docs/research/09-dispatch.md) の評価手順を固定し、検査実装に着手。

## 最初の5分

1. [共通指示](AGENTS.md) と [直近の記録](LOG.md) を読む。新規なら git clone https://github.com/kajisho5/flux.git で取得し、flux に移動する。既存の作業ツリーでは未保存の変更を保全する。
2. ルートで python3 research/check_repo.py を実行する。25件のID、相対リンク、有限モデルの出力を確認できる。
3. [判断記録](docs/research/08-decision.md)と[実測表](research/r13/results/summary.md)を読む。再集計は python3 research/r13/analyze.py research/r13/results/*.csv 。

## 作業一覧

| ID | 状態 | 成果物・完了条件 |
|---|---|---|
| R00 | 完了 | [調査設計](docs/research/protocol.md) |
| R01–R07 | A完了 | [13件](docs/research/01-foundations.md) と [12件](docs/research/02-execution.md) の一次資料。全件のコード監査や追試ではない |
| R07b | 限定コード調査済み | [Blood・Rattleと計測スイート](docs/research/03-blood-rattle.md) |
| R08–R09 | 初回照合済み | [GEGL、libvips、関連分野](docs/research/04-neighbors.md) |
| R10 | 初稿・有限モデル照合済み | [検査出力](research/model-output.txt)。速度は未測定 |
| R11 | 完了 | [反証調査と費用](docs/research/07-counterexamples.md) |
| R12 | 合格 | [照合ログ](research/r13/check.log) 74,640件、不一致0 |
| R13 | 主要比較済み | [再現手順](research/r13/README.md) ・ 速度は3条件と再点検1回。残り33条件は出力照合のみ |
| R14 | 作業中 | 画像を走査する前に省略不能を判定する方法と、初期化を遅らせる方法を比較 |

## R14 の最初の作業

1. docs/research/09-dispatch.md を作成。R13の固定版を維持し、全設定の出力が等しいケース、一部だけ異なるケース、すべてが異なるケースを定義する。
2. 切替の未来を参照しない条件で、全処理、遅延ペア表、単純な全域判定と比較する。構築を遅らせる場合に必要な入力・出力の保持費用と、短い操作列での上限を事前に書く。
3. 全値が混在する負例と、画面表示を伴う実用途の選定を行う。新規性を主張する前に既存の実行時特殊化や索引構築の手法と照合する。実験の続行または棄却と理由を記録する。

## 未決

言語かライブラリか、実装言語、名称、ライセンス、AIの役割、性能目標は未決。公開リリースなし。会話やローカル環境への依存なし。
