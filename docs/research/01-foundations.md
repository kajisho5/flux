# R01–R03 言語・コンパイラ・探索

2026-12-27 閲覧。証拠A。リンク先の指定箇所を読んだ記録。右列はFLUXへの提案。版表記のない文書は閲覧日基準で、動作の固定には使わない。全ソース調査・性能追試は未実施。

## R01 何を開発者に宣言させるか

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 01 | [Rust](https://doc.rust-lang.org/book/ch13-04-performance.html) | Book 13.4。文字列検索のループとイテレータを比較。高水準の記法でも同等の性能が出る例。 | 構文の短さから速度は推定できない。Releaseで自然なイテレータ版と手書き版を両方試す。 |
| 02 | [Zig](https://ziglang.org/documentation/0.14.1/) | 0.14.1 言語リファレンスの comptime 引数と未解決値のエラー例。静的に確定する値を要求できる。 | 動的に変わる値をすべて固定すると使えない。画像の型を静的、更新矩形を動的に分けた場合を調べる。 |
| 03 | [Mojo](https://docs.modular.com/mojo/manual/parameters/) | Parameterization。型と値をコンパイル時のパラメータとして渡し、実行時引数と区別。 | 全解像度で特殊化せず、生成時間とコード量を含めて共通実装との損益分岐点を測る。 |
| 04 | [Julia](https://docs.julialang.org/en/v1/manual/performance-tips/) | Performance Tips の関数境界と型未指定の大域変数。引数で依存を明示することを推奨。 | 変更の検知には依存の把握も必要。関数外の可変状態を暗黙に読む場合はキャッシュを許さない案。 |
| 05 | [Bend](https://github.com/HigherOrderCO/Bend) | [Bend 2 のREADME](https://github.com/bendlang/bend) で性質と証明により意図の検証を目指す。旧URLから転送。 | 作者の性能目標と達成値を分ける。旧版の並列実行モデルを現行の保証と解釈しない。証明対象にする性質をまず列挙する。 |

## R02 既存バックエンドの役割

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 06 | [LLVM](https://llvm.org/docs/Vectorizers.html) | Auto-Vectorization。ループと独立したスカラー演算を束ねるSLPが別にあり、ループの幅や展開にコストモデルを使う。 | SIMDの手柄を二重計上しない。基準実装の最適化レポートと生成命令を保存する。 |
| 07 | [MLIR](https://mlir.llvm.org/docs/DialectConversion/) | Dialect Conversion。変換先で許される操作を定義し、書き換えを適用。部分変換では未変換の操作を残せる。 | 混在表現の許可範囲を定義する。未変換部分を実行できる保証は別途必要。 |
| 08 | [GCC](https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html) | Optimize Options の O2/O3 とベクトル化関連フラグ。最適化レベルが探索内容に影響。 | 言語名だけでは比較不能。コンパイラ版、CPU、実際のフラグを固定。精度条件を変えた結果は別表にする。 |
| 09 | [Cranelift](https://cranelift.dev/) | 公式概要。ホストから組み込めるIR→機械語変換器。JITに必要な生成時間を重視。 | 初回と繰り返しを分ける。短命なプレビュー処理で生成費用を回収できるかが選択条件。 |

## R03 何を最適化するか

| ID | 一次資料 | 読んだ範囲と仕組み | 制約と検証案 |
|---|---|---|---|
| 10 | [TVM](https://www.usenix.org/conference/osdi18/presentation/chen) | OSDI 2018 抄録。深層学習向けにグラフ全体と個別演算の両方を最適化。 | 論文の対象は限定される。FLUXでは処理の省略と個々の演算の高速化を別々に無効化して寄与を測る。 |
| 11 | [Halide](https://halide-lang.org/docs/tutorial/lesson_08_scheduling_2.html) | Lesson 8 の inline と compute_root。中間結果を都度計算する方法と一時領域を確保して共有する方法を示す。 | 融合で再計算が増える場合がある。点演算に加え近傍を参照する処理でメモリと再計算を測る。 |
| 12 | [Triton](https://triton-lang.org/main/python-api/generated/triton.autotune.html) | autotune API の key と reset_to_zero。実測のため同じカーネルを複数回走らせ、更新先が繰り返し書き換わり得る。 | 探索は本番状態から隔離する。累積処理が試行回数に依存しないことを試験する。 |
| 13 | [XLA](https://openxla.org/xla/gpu_architecture) | GPU Architecture の Fusion。複数の演算を一つのGPUカーネルにまとめ、中間結果のメモリ往復を抑える。 | 転送や起動の費用は残る。CPUに結果を戻す用途とGPU常駐の用途を別に測る。 |

## 小括

型・形状・副作用・更新情報のうち、既存コンパイラがすでに扱う情報と、アプリだけが知る情報を分ける。後者の受け渡しが効果を生むなら、最初に比較すべき相手は同じ情報を受け取る小さなAPIである。
