# genome-lib

ゲノム再配置アルゴリズムのC++20ライブラリです。主に次を含みます。

- Labarre (2018) ApproximateSBPBI
- 符号付き・重複あり・不均衡ゲノムの基本表現
- Siqueira et al. (2024) 第3節 Random Packings、第4節 Genetic Algorithm、
  第5節 indel potentialによるgain
- 論文の主張のLean 4による検証（[formal/](formal/README.md)）

以前のCコードは削除済みで、gitの履歴から参照できます。C++移行の判断と対応関係は
[C++書き直し資料](docs/cpp_rewrite/README.md) を参照してください。
ドキュメント全体の入り口は [docs/README.md](docs/README.md) です。

## ビルド

```bash
make            # libgenome.a と CLI ./genome
make test       # 全テスト
make sanitize   # AddressSanitizer/UndefinedBehaviorSanitizer付きテスト
make format     # clang-format
```

CMake（`CMakeLists.txt`）でも同じソースをビルドできます。

公開ヘッダは `include/genome/` 以下、実装は `src/` 以下です。

## CLI

```bash
./genome sbpbi 5 3 2 4 1
./genome exhaustive 7
./genome generate 10 42
./genome benchmark 100 1000 42

# random-packing "S" "P" [trial数] [seed]
./genome random-packing "+1 -2 -2 -1 -2 +3" "+2 +2 -1 +2 -4 +3" 100 42

# genetic-algorithm "S" "P" [r] [p] [m] [seed]
./genome genetic-algorithm "+1 -2 -2 -1 -2 +3" "+2 +2 -1 +2 -4 +3" 1000 100 0.2 42
```

- ゲノムは `+1 -2 -2 +3` の形で引数ごと引用符で囲みます。
- 重複ラベルとS/Pで異なる長さを許可します。
- 論文の左右番兵は内部で作るため、`+0` などは入力しません。
- `random-packing` のgainはcycle数、`genetic-algorithm` のgainは論文第5節の
  `g(H) = |H| − Σλ(C)` です。
- `genetic-algorithm` の省略値は論文の実験と同じ `r=1000, p=100, m=0.2` です。
  出力の `best gain per generation` はelitismにより単調非減少です。
- seedを同じにすると同じ結果を再現できます。省略値は42です。

## Siqueira et al. (2024) のAPI

| ヘッダ | 内容 |
|---|---|
| `sequeira/adjacency_graph.hpp` | adjacency graph `G(S, P)` |
| `sequeira/cycle_packing.hpp` | partial/complete packing、validator、`TryAddCycle` |
| `sequeira/random_packings.hpp` | `BFS_PACK`（`Complete`）とAlgorithm 1 |
| `sequeira/gain.hpp` | run数 `Λ(C)`、indel potential `λ(C)`、gain `g(H)` |
| `sequeira/genetic_algorithm.hpp` | Algorithm 2（selection, crossover, mutation, elitism） |

gain関数と `std::mt19937_64` は呼び出し側から注入します。
各関数の性質（BFS_PACKが必ず完成する、elitismで最良gainが減らない など）は
`formal/Siqueira2024/` でLeanにより証明されており、C++テストは同じ性質を検査します。
