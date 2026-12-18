# genome-lib C++書き直し

## 目的

現在のC実装を破棄せず参照実装として残し、C++版を段階的に作る。
最初の移植対象は、符号付き・重複あり・不均衡なゲノムと、Siqueira et al. (2024)
第3節のRandom Packingsである。SBPBIなど他のアルゴリズムは、その基盤が安定した後に
個別に移植する。

C++化の目的は、単なる構文変換ではない。

- メモリ所有権をRAIIで明確にする
- vertex ID、edge ID、occurrence IDの取り違えを型で防ぐ
- graph、packing、探索状態の不変条件をクラス境界で守る
- RNGとgain関数を注入し、再現可能なテストを維持する
- 論文固有処理と一般的なゲノム表現を分離する

## 現在のC参照実装

参照対象は次のとおり。

- `includes/genome.h`, `srcs/genome/`：符号付きゲノム
- `work/sequeira/rp_graph.c`：adjacency graph
- `work/sequeira/rp_packing.c`：packingとvalidator
- `work/sequeira/rp_random.c`：`BFS_PACK`とRandom Packings
- `work/sequeira/rp_display.c`：cycleと対応表の表示
- `work/sequeira/test_random_packing.c`：自動テスト
- `work/sequeira/rp_examples.c`：人間が確認する固定例

参照実装の実行方法：

```bash
make test-sequeira-rp
make examples-sequeira-rp
make -C tests run
```

## 実装状況

ルートの `src/`, `include/`, `apps/`, `tests/` が既定実装である（旧 `cpp/` から移動、
旧C実装は削除済みでgit履歴に残る）。Random PackingsのPhase 1〜6に加え、旧Cライブラリの
行列、グラフ、順列、I/O、ApproximateSBPBIをC++の値型APIへ置換した。

- `Genome`：符号付きparser、RAII/value semantics
- `AdjacencyGraph`：型付きID、vertex別incidence、構築時validator
- `CyclePacking`：partial/complete validator、occurrence対応
- `RandomPackingGenerator`：partial packingを完成するBFSと複数trial選択
- `CyclePacking::TryAddCycle`：他packingのcycleを、partial性を保つときだけ追加
- `gain.hpp`：run数 `Λ(C)`、indel potential `λ(C)`、論文のgain `g(H) = |H| − Σλ(C)`
- `GeneticAlgorithm`：第4節Algorithm 2（tournament selection、crossover、
  mutation、elitism）。省略値は論文実験の `r=1000, p=100, m=0.2`
- テスト：固定5例、同一engine stateの再現性、200件の生成ケース
- `Matrix<T>`：連続領域所有、次元検証、積・頂点交換
- `graph::Graph`：有向／無向、重み、変換、生成、line graph
- `Permutation` / `BreakpointGraph` / `ApproximateSbpbi`
- `io`：RAII streamと例外によるmatrix/permutation I/O
- `distance.hpp`：第5節の下界lb、`REM_RUN`、Algorithm 3、packingによるortholog付け替え
- `reversal.hpp`：符号付き反転距離（Hannenhalli–Pevzner）と最適反転列。n ≤ 7の全符号付き順列で
  BFSの厳密値と一致することを確認済み
- `genome` CLI：SBPBI、全探索、生成、benchmark、Random Packings、GA、RID

実行方法：

```bash
make test
make sanitize
```

正式なビルド定義は `CMakeLists.txt` にある。CMakeがない環境でも同じソースを
検証できるよう、依存のないルートの `Makefile`（`-O2`）も提供する。

## 推奨する技術的な基準

- 言語：C++20
- ビルド：CMake 3.20以上
- テスト実行：CTest
- フォーマット：clang-format
- 警告：GCC/Clangの `-Wall -Wextra -Wpedantic -Werror`
- sanitizer：AddressSanitizerとUndefinedBehaviorSanitizer
- 所有コンテナ：`std::vector`, `std::string`
- 非所有参照：`std::span`, `const&`
- 乱数：呼び出し側から渡す `std::mt19937_64`

これは初期提案である。C++23の `std::expected` や外部テストフレームワークを採用するかは、
基盤移植開始時に決める。アルゴリズム仕様はその選択に依存させない。

## 移植の完了条件

C++版Random Packingsの完了条件は次のすべてを満たすことである。

1. [behavioral_spec.md](behavioral_spec.md) の不変条件を満たす。
2. [reference_cases.md](reference_cases.md) の全ケースを通す。
3. 空ゲノムと重複・符号・不均衡を扱える。
4. 同一seedのC++実行同士で結果が再現する。
5. sanitizerでエラーがない。
6. C参照実装と同じ入力について、graph規模、未対応数、packing validity、gainが一致する。

CとC++で乱数ライブラリが異なるため、同じ数値seedから同一cycleを得ることまでは
要求しない。比較対象は意味的な正しさと、固定fixtureで指定した最適候補値である。

## 対象外

第4節のGenetic Algorithmと第5節（gain、`REM_RUN`、RIDのAlgorithm 3）は実装済み。
残りは次のとおり。

- RTID（transpositionを含む距離）用のR_ALG
- `SortByReversals` の高速化（現在は距離オラクルによる貪欲法でO(n^5)）
- 第6節の実験の再現（シミュレーションデータ生成、MSOAR/ILPとの比較）
- 文字列ラベルの生物学的データ形式
- 大規模入力向けのimplicit gray-edge最適化
- GUIによるgraph可視化

これらは着手時に別の設計文書を作る。

