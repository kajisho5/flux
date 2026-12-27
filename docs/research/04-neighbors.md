# R08–R09 変更の種類と先行技術の照合

2026-12-27 JST。最初の25件を調べた後に追加した範囲。論文の提案、実装の観察、FLUXの仮説を分けた。自前の速度測定はまだない。

## R08 何を変えた時の計算を省くか

| 変化 | 既存の強い対照 | 採否の目安 |
|---|---|---|
| ソースを1行変更 | Bloodのような変更後の再検査 | 開発待ち時間が主題。実行時の高速化と分け今回保留 |
| 映像の一部だけを更新 | 手動の変更矩形、GEGL、Direct2D | 既存技術が強い。全面処理だけに勝っても採用しない |
| 入力は固定で処理設定を変更 | 全設定の結果キャッシュ、値集合、設定ペアごとのビット表 | どの設定間でも同じ出力になる領域を探す。繰り返し利用と追加メモリの両方を比較できるので最初の候補 |
| 毎回異なる動画フレーム | 変換表を使う全画面処理、既存のGPU処理 | 上の仮定が壊れる負例。高速化の対象外と切り捨てず退避費用を測る |
| 任意の関数をAIで再実装 | 同一予算の規則探索と既存コンパイラ | 等価性と探索費用の切り分けが難しい。小さな対象で検証してから再検討 |

## R09 近い実装の経路（証拠B、限定範囲）

### GEGL ・ 5a03c4869ba0d494322100f9d779ee6852a4db19

[入口と伝播](https://github.com/GNOME/gegl/blob/5a03c4869ba0d494322100f9d779ee6852a4db19/gegl/graph/gegl-node.c#L758-L843)。矩形を指定しない場合はノードの保持範囲を使用。キャッシュを無効化して接続先に伝え、合流先で矩形を包む。[別方式とトレードオフ](https://github.com/GNOME/gegl/blob/5a03c4869ba0d494322100f9d779ee6852a4db19/gegl/graph/gegl-node.c#L651-L662)には細かい領域の追跡と管理費の違いが書かれている。確認したソースでは切替マクロの定義はコメントになっている。個別ビルドのフラグは未確認。

[演算への委譲](https://github.com/GNOME/gegl/blob/5a03c4869ba0d494322100f9d779ee6852a4db19/gegl/operation/gegl-operation.c#L218-L242)は空領域や素通しを分け、[既定処理](https://github.com/GNOME/gegl/blob/5a03c4869ba0d494322100f9d779ee6852a4db19/gegl/operation/gegl-operation.c#L460-L465)は入力矩形を返す。[近傍処理](https://github.com/GNOME/gegl/blob/5a03c4869ba0d494322100f9d779ee6852a4db19/gegl/operation/gegl-operation-area-filter.c#L158-L214)では参照範囲の分だけ広げ、端の折り返しにも対応。したがって、矩形伝播だけを新機能の根拠にできない。試験には離れた2点、非対称フィルタ、端をまたぐ読み出しが必要。

### libvips ・ e5f525ece33bbb5fc17f7d8f45ae2a032281e5e8

[画像単位の入口](https://github.com/libvips/libvips/blob/e5f525ece33bbb5fc17f7d8f45ae2a032281e5e8/libvips/iofuncs/image.c#L1398-L1436)が下流をたどって無効化を通知し、[ハンドラ](https://github.com/libvips/libvips/blob/e5f525ece33bbb5fc17f7d8f45ae2a032281e5e8/libvips/iofuncs/image.c#L1036-L1060)が領域に反映する。[単独の領域](https://github.com/libvips/libvips/blob/e5f525ece33bbb5fc17f7d8f45ae2a032281e5e8/libvips/iofuncs/region.c#L2140-L2158)のフラグ設定だけでは下流全体への通知を代替できない。[バッファの再準備](https://github.com/libvips/libvips/blob/e5f525ece33bbb5fc17f7d8f45ae2a032281e5e8/libvips/iofuncs/region.c#L556-L575)では古いバッファを手放し、再確保できなければエラーを返す。FLUXでも保持データの寿命、依存の伝播、失敗後に返せる出力を区別する。

両者とも上記の経路のみを読んだ。動作テスト・全APIの確認は未実施。該当ファイル冒頭の表記は [GEGL](https://github.com/GNOME/gegl/blob/5a03c4869ba0d494322100f9d779ee6852a4db19/gegl/graph/gegl-node.c#L1-L14) がLGPL v3以降、[libvips](https://github.com/libvips/libvips/blob/e5f525ece33bbb5fc17f7d8f45ae2a032281e5e8/libvips/iofuncs/image.c#L30-L43) がLGPL v2以降。実装はコピーしていない。配布・リンクの判断は別途要確認。

## さらに近い先行例（証拠A）

| 分野・確認箇所 | 既存の仕組み | 新規と主張できない要素 |
|---|---|---|
| [Direct2D APIの注記](https://learn.microsoft.com/en-us/windows/win32/api/d2d1_1/nf-d2d1_1-id2d1devicecontext-geteffectinvalidrectangles) | エフェクトを通って伝わる無効矩形を取得。描画の縮小は自動ではない | 変更通知と実行の分離 |
| [Hou, Efficient Incremental Computation for Halide, §3–4](https://tylerhou.com/eicfh/eicfh.pdf) ・ [POPL 2024学生研究枠](https://popl24.sigplan.org/details/POPL-2024-student-research-competition/22/Efficient-Incremental-Computation-for-Halide) | 入力変更を出力へ伝えてから、必要な計算を逆向きに求める提案。手書き版との比較はこの資料では計画段階 | 手書き差分処理の自動生成という着想 |
| [ボリューム描画、p.2](https://diglib.eg.org/server/api/core/bitstreams/a63bb43e-a582-4f36-b1d0-667595ab5abd/content#page=2) | 空間の各部分に含まれる値と伝達関数をビット列で表し、可視要素の有無を判定 | 値の出現ビット列との交差 |
| [ClickHouse、set索引](https://clickhouse.com/docs/concepts/features/performance/skip-indexes/skipping-indexes) | ブロックごとの値集合で読み飛ばす。異なる値が多いと費用が増える | ブロック要約による処理省略 |
| [Cai ほか、抄録](https://arxiv.org/abs/1312.0658) | 高階関数を含むプログラムに対し差分を扱う関数を静的に生成 | 関数の変更を計算対象にすること |
| [Yang・Lamの研究を扱う講義資料、p.20付近](https://www.cs.utexas.edu/~lam/396m/slides/Network_Verification_Using_Atomic_Predicates.pdf#page=20) | 複数の判定結果が一致する対象を同じ組に分類 | 判定結果による同値類への圧縮 |

## 検索範囲と残り

主な検索語は incremental computation Halide、dirty region invalidation GEGL、palette change dirty tiles、transfer function bitfield empty space skipping、set skipping indexes、atomic predicates equivalence classes。GitHub、著者公開PDF、学会ページと公式APIを対象にした。網羅検索や特許調査は行っていない。次は設定の同値関係を対象に、関係データベースの列比較、有限関数の分割、再構成可能な画像処理に同じ提案が存在しないか探す。未発見だけでは独自性の証拠にならない。
