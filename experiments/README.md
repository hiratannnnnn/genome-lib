# experiments

Siqueira et al. (2024) 第5節（reversal + indel 距離）の研究用の総当たりツール。
`make` ではビルドされない。結果と考察は
[docs/sequeira/findings_rid.md](../docs/sequeira/findings_rid.md) にまとめてある。

```bash
make   # libgenome.a
c++ -std=c++20 -O2 -Iinclude -Iexperiments experiments/<file>.cpp libgenome.a -o /tmp/x
```

| ファイル | 内容 |
|---|---|
| `rid_exact.hpp` | lb の直接計算、BFS と IDA* による厳密距離 |
| `rid_opt_alg3.hpp` | lb を 1 ずつ減らす挿入列の最善・最悪、挿入を先に行う形での厳密値 `InsertionFirst` |
| `rid_remrun.hpp` | 論文が許す REM_RUN の選択肢の総当たり列挙 |
| `rid_moves.hpp` | 改良版の手の集合（REM_RUN、run ブロック、run 2 つの連結）の試作 |
| `rid_validate.cpp` | 改良版と厳密値の照合（進化モデル、hurdle、ブロック挿入） |
| `rid_fortress.cpp` | fortress を含む例での照合 |
| `rid_exhaustive_improved.cpp` | 小さい例の網羅照合 |
| `rid_bench.cpp` | n=100〜200 での速度と、最適と保証できる割合 |
| `rid_worst.cpp`, `rid_family*.cpp`, `rid_remrun_*.cpp` | Algorithm 3 の悪化例（5/4、4/3、8/7） |
| `rid_one.cpp`, `rid_options.cpp`, `rid_remrun_tree.cpp` | 1 例ずつの解析 |
