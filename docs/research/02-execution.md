# R04–R07 グラフ・検証・差分・AI

2026-12-27 閲覧。証拠A。右列はFLUXで検証する提案。版表記のない文書は閲覧日基準。リンク先で確認した部分に限り、性能追試や網羅的コード監査は含まない。

## R04 既存ソフトをどこまでグラフ化するか

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 14 | [JAX](https://docs.jax.dev/en/latest/jit-compilation.html) | JIT解説。トレースで得た jaxpr に Python のリストへの追記が現れない例。 | 出力の数値一致だけでは外部状態を検証できない。ログ出力や可変状態を含む境界を明示し、未知の処理は元の経路で実行する。 |
| 15 | [TensorFlow](https://www.tensorflow.org/guide/function) | tf.function ガイド。入力の型などに対応するグラフを作り、条件が変わると再トレースする。 | 解像度と型を頻繁に変える入力で、キャッシュ件数、初回遅延、再生成時間を測る。 |
| 16 | [PyTorch](https://docs.pytorch.org/docs/2.16/user_guide/torch_compiler/compile/programming_model.common_graph_breaks.html) | 2.16 Common Graph Breaks の誤った関数呼び出しと強制eager実行による切り分け例。 | 元コードのエラーと変換器の失敗を区別する。変換を無効にして同じ入力を再生する手段を設ける。 |

## R05 書き換えの根拠

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 17 | [egg](https://egraphs-good.github.io/egg/egg/tutorials/_01_background/index.html) | チュートリアルの等価飽和と抽出。等価な候補をまとめ、コスト関数に従って一つを取り出す。 | 規則自体が誤れば結果も誤る。丸めや飽和をまたぐ変形は禁止し、コスト推定と実測を比較する。 |
| 18 | [Souper](https://github.com/google/souper) | README。SMTを使ってLLVM IRの局所最適化漏れを探す。公開リポジトリは2025-10-30にアーカイブ。 | 既存ツールをそのまま必須依存にしない。局所変形の探索範囲と打ち切りを決める。 |
| 19 | [Alive2](https://github.com/AliveToolkit/alive2) | README のLLVM変換検証に関する警告。手続き間変換は未対応で、見かけ上の反例が出る場合がある。 | 変換単位を明記。未対応や時間切れを証明済みとして扱わない。領域の更新漏れは別の検査が要る。 |

## R06 キャッシュの正しさ

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 20 | [Differential Dataflow](https://www.microsoft.com/en-us/research/publication/differential-dataflow/) | Microsoft Research 掲載の論文抄録。変更を扱う計算モデルを入れ子の反復へ拡張。 | 反復を持つ集合処理の成果を密な画像処理へ一般化できない。変更記録の費用とメモリを含めて評価する。 |
| 21 | [Adapton](https://matthewhammer.org/adapton/) | 著者ページの抄録。観測者と内部の計算を分け、要求された出力に必要な再計算を行う。 | 表示範囲外での変更を捨てると後で古い値を返す。非表示で変更→再表示をテストに含める。 |
| 22 | [Salsa](https://github.com/salsa-rs/salsa) | README Key idea。入力と純粋な問い合わせを分け、キーから得た値を再利用する。 | キーの粒度が重要。画像単位、タイル単位を比較し、ピクセル形式や設定変更時の無効化を試す。 |

## R07 AIの役割

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 23 | [AlphaDev](https://deepmind.google/blog/alphadev-discovers-faster-sorting-algorithms/) | 開発元の解説。命令を順に選び、整列の期待結果と照合する。小規模整列などが対象。 | 有限の小さな入力空間なら全列挙できる。8ビット単項変換なら256入力で構成後の表を検査。画像全体の保証にはならない。 |
| 24 | [AlphaEvolve](https://deepmind.google/blog/alphaevolve-a-gemini-powered-coding-agent-for-designing-advanced-algorithms/) | 開発元発表のGemini学習事例。行列積の一カーネルで23%高速化、全学習時間で1%短縮との報告。 | 機材・生データ・母数を本調査で再確認していない。FLUXの予測値に転用せず、局所速度と全体時間を両方記録する。 |
| 25 | [Tacit](https://github.com/weetster/tacit) | README Phase 6。LLMの読み書きを重視し、Tacit-LiteからLLVM IRとネイティブコードへ変換すると説明。 | AIの記述成功率と生成物の実行速度は別指標。構文だけ変えて同一の演算に変換した場合を対照にする。 |

## 小括

再利用に必要な情報が取れない処理を最初から対象外と明示する。AIなしで同じ候補を列挙できる小規模な条件から始め、AI探索の評価では候補評価回数と総時間をそろえる。
