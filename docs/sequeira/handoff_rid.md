# 引き継ぎ：reversal + indel 距離の研究（自律作業用）

2026-12-18 時点。前任のセッション（ユーザーの PC 上）から、研究室サーバ `conn`（ホスト名 turan、
14 コア、61GB）上のエージェントへ引き継ぐ。ユーザーからの依頼は次のとおり。

> Siqueira et al. (2024) の論文から地続きのところで新しい発見をしたい。
> 候補 B「run をまとめて挿入する、簡単で実際上ほぼ厳密なアルゴリズム」を進める。

まず `CLAUDE.md` と [findings_rid.md](findings_rid.md) を読むこと。研究の結果はすべて後者にある。

## 1. ここまでの到達点

- **論文の主張の確認**：lb ≤ d、Lemma 1、Theorem 1 はすべて成り立つ。
- **Algorithm 3 の悪化例**：近似比は 4/3 以上（単一の例）、系列としては 5/4 以上。
  REM_RUN 方式では、選び方をどう工夫しても 8/7 倍を下回れない。
- **最適解の形**：挿入 → 反転 → 削除の順に並べた解の中に、必ず最適解がある（入れ替えの議論で示せる）。
- **改良版** `ImprovedReversalIndelDistance`（`include/genome/sequeira/distance.hpp`）
  - 候補の手：REM_RUN すべて、run ブロックを任意の breakpoint へ、2 つの run の連結を任意の breakpoint へ。
  - 評価：その後を既定の Algorithm 3 で最後まで進めた手数。同点の候補はノード数の上限付きで分岐探索する。
  - 照合した範囲では、最終版が厳密値を外した例はまだない（findings_rid.md 6.2）。
  - 証明はない。breakpoint への制限が安全かどうかも未証明。
- **基盤**
  - `ReplicaFreeDiagram`：重複のない文字列専用の O(n) 版。
  - `AllRemRuns`：論文が許す REM_RUN の全列挙。
  - `SortByReversals` の高速化。
  - 研究用の総当たりツール一式（`experiments/`）。

## 2. 環境

```bash
# C++
make -j8 && make test            # 必ず通すこと
make sanitize                    # 最後の変更の後、まだ実行していない
# 実験（make ではビルドされない）
mkdir -p bin && c++ -std=c++20 -O2 -Iinclude -Iexperiments experiments/<f>.cpp libgenome.a -o bin/<f>
# Lean（必要なときだけ。初回は cache get）
cd formal && lake exe cache get && lake build
```

- 重い計算は `nice -n 10` を付けて `nohup` で回し、結果は `out/`（git 管理外）に書く。
- 14 コアあるが、ほかの人も使うサーバなので、並列は 10 本程度までにする。
- `pkill -f` は、自分のシェルのコマンド行にも一致するパターンで使わないこと（前任はこれで自分のシェルを止めた）。
  `pgrep -x <name>` で名前一致にする。
- 前任が始めた最終版の検証が `~/genome-lib-exp/out/` にある（同じソースの別コピー）。
  `done.txt` ができれば完了。`LIBMISS` で始まる行は、厳密値を外した例。

## 3. やること（優先順）

1. **検証の回収**：`~/genome-lib-exp/out/*.txt` を集計し、findings_rid.md 6.2 の表を最終版の数字に更新する。
2. **反例が出たら**：`experiments/rid_trace.cpp` と `rid_diagnose.cpp` で原因を切り分ける。
   - 切り分ける候補は三つ：breakpoint への制限、同点探索の上限、手の集合（run 3 つの連結が要るか）。
   - 直したら、その例をテスト `TestImprovedDistance` の既知例に追加する。
3. **規模を広げた検証**：最終版で、まだ調べていない範囲を確かめる。
   - 網羅：c=6 で固有 2 個、c=5 で固有 3 個など。`rid_exhaustive_improved.cpp` を引数で使う。
   - hurdle の多いランダムな例：hurdle 5〜6 個、固有 4〜6 個。
   - 厳密値は `InsertionFirst`（挿入を先に行う形での総当たり）で求める。IDA* より速い。
4. **予想の整理と証明の試み**
   - 「run 2 つの連結挿入と同点探索で常に厳密」という予想が成り立つかを考える。
   - 「breakpoint に限ってよい」ことも同様に考える。
   - 4 節の正規形定理（挿入 → 反転 → 削除）は Lean で形式化できる見込みがある（`formal/Siqueira2024/`）。
5. **論文の第 6 節の実験の再現**
   - 重複ありの模擬データ（n=200、アルファベット 10〜50、操作 10〜50）を作る。
   - GA で対応付けたあと、論文の Algorithm 3 と改良版で距離を比べる。
   - n=200 では探索が重い（1 例で数十秒）。`max_search_nodes` を下げるか、lb の差分計算で高速化する。
6. **成果のまとめ**：findings_rid.md を論文の草稿として読める形に整える。

## 4. 作業のルール

- 作業ブランチは `research/rid`。区切りごとにコミットし、`git push origin research/rid` してよい。
  `main` へは push しない。
- コミットメッセージは英語で、何をなぜ変えたかを書く。
- `CLAUDE.md` の規約を守る：C++20、警告はすべてエラー、Lean で `sorry` と `native_decide` は禁止。
- 結果は誇張しない。検証した範囲と、未証明の部分をはっきり分けて書く。
- 報告はユーザー向けに日本語で、findings_rid.md に追記する。
