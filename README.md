# FLUX

既存ソフトの計算をどこまで省けるか、結果の正しさと利用者が待つ時間の両方で調べる公開研究プロジェクトです。現在は先行技術の調査段階です。言語名は仮称で、配布可能なコンパイラはまだありません。

**[現在地と次の作業](STATUS.md)** · [作業指示](AGENTS.md) · [調査設計](docs/research/protocol.md) · [経緯](LOG.md)

## 研究の問い

既存アプリの一部を置き換えるだけで、よく最適化された既存実装を上回れる条件は何か。特に、変更範囲の伝達、複数処理の融合、実行環境別の探索を組み合わせる価値を調べます。言語・ライブラリ・コンパイラ拡張を同じ基準で比較します。

## 引き継ぎ

会話履歴や特定のAIサービスは不要です。STATUS.md の「次の一手」から開始し、AGENTS.md に従って作業単位ごとに記録を残してください。日付は日本時間。履歴の正本はこのリポジトリです。

## 調査結果

- [R01–R03 言語、コンパイラ、配置最適化の13件](docs/research/01-foundations.md)
- [R04–R07 グラフ、検証、差分、AIの12件](docs/research/02-execution.md)
- [R07b Blood・Rattleの実装と比較方法](docs/research/03-blood-rattle.md)
- [R08–R09 仮説の比較、GEGL・libvipsと類似手法](docs/research/04-neighbors.md)
- [R10 設定変更時の再利用条件と反例](docs/research/05-hypothesis.md)
- [比較実験の事前設計](docs/research/06-evaluation.md)

## 最初の仮説

入力が同じでも、設定を変えると普通は計算をやり直します。例えば暗部だけを調整する場合、明るい部分の出力は使い回せます。どの設定の組なら結果が変わらないかを、領域ごとに小さな表で表す方法を検討中です。

Python 3.12 の標準ライブラリで、有限モデルと文書の整合性を確認できます。

```sh
python3 research/check_model.py
python3 research/check_repo.py
```

32,256件の小さなモデル照合で不一致は0件。実機での高速化、新規性、汎用言語が必要かどうかは未確認です。

[反証調査と費用比較](docs/research/07-counterexamples.md)
