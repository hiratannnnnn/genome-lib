# CからC++への移植計画

## 基本方針

大規模な一括置換を行わない。各phaseでC++単体テストとC参照実装との比較を通し、
次へ進む。C版のbugまで無条件に再現せず、[behavioral_spec.md](behavioral_spec.md) を
正とする。

## C/C++対応表

| C参照実装 | C++候補 | 移植上の変更 |
|---|---|---|
| `t_gene` | `genome::Gene` | enum classでorientationを型付け |
| `t_genome` | `genome::Genome` | `std::vector`所有、RAII |
| `t_rp_vertex` | `sequeira::Vertex` | `VertexId`とenum class |
| `t_rp_edge` | `sequeira::Edge` | `EdgeId`, `std::optional<EdgeId>` twin |
| `t_rp_graph` | `sequeira::AdjacencyGraph` | constructor完了時にvalid |
| `t_rp_cycle` | `sequeira::AlternatingCycle` | `std::vector<VertexId>` |
| `t_rp_packing` | `sequeira::CyclePacking` | container所有、graphはconst参照 |
| `t_rp_rng` | `std::mt19937_64` | engineを注入 |
| `rp_graph_build` | `AdjacencyGraph::Build` | 値を返すfactory |
| `rp_packing_validate` | `IsValidPartial/Complete` | invariant別に分離 |
| `rp_bfs_pack` | `RandomPackingGenerator::complete` | partialから完成可能 |
| `rp_random_packings` | `RandomPackingGenerator::run` | optionsとgainを注入 |
| `rp_packing_partner` | `CyclePacking::partner` | `std::optional`で未対応 |
| `rp_display.c` | formatter/`operator<<` | algorithmから分離 |

## Phase 0: C参照状態の固定

完了条件：

- `make test-sequeira-rp` が成功する。
- `make examples-sequeira-rp` の結果を確認する。
- `make -C tests run` が成功する。
- [reference_cases.md](reference_cases.md) の値をfixtureとして記録する。

C++移植中にC参照実装へ機能追加しない。仕様修正が必要な場合は、先にbehavioral specと
reference caseを更新する。

## Phase 1: GeneとGenome

実装：

- `Gene`, `Orientation`, `Genome`
- signed integer parser
- label occurrence count
- stream表示

必須テスト：

- 空列
- `+1 -2 -2 +3`
- malformed token、0、overflow
- copy/move
- orientationを無視したoccurrence count

このphaseではgraphを作らない。

## Phase 2: AdjacencyGraph

実装：

- typed vertex/edge ID
- virtual boundary
- black neighbor
- red candidatesとquota
- gray candidatesとtwin
- vertexごとのincidence
- graph validator

必須テスト：

- vertex/edge数をreference casesと比較
- black neighborの対称性
- gene vertexのred edgeが一つ
- gray twinの相互参照
- opposite orientationでgray endpointがcrossする
- 空列同士と片側空列

## Phase 3: CyclePacking

実装：

- empty partial packing
- selected alt edge、covered vertex、cycle一覧
- twin予約
- red quota count
- partial/complete validator
- occurrence partner extraction
- cycle一行表示

このphaseでは、テストfixtureから手動packingを構築してvalidatorを確認する。
Random探索の失敗とvalidatorの失敗を混ぜない。

## Phase 4: BFS_PACK

実装：

- uncovered startの乱択
- alternating BFS state
- pathごとのgray twin予約
- red quota pruning
- shortest feasible cycle追加
- partial packingからのcompletion

必須テスト：

- 全出力がcomplete/valid
- 同じengine stateで再現
- reference cases
- 200以上の小さいランダムGenome pair
- 小さい入力の全対応列挙oracleとの比較

## Phase 5: Random Packings

実装：

- `trials` candidates
- injectable gain
- maximum選択
- tie時に最初の候補を維持
- options validation

必須テスト：

- `trials=0` を拒否
- default cycle gain
- custom gain
- 論文Fig. 1で複数候補を生成し、最大gainを返す

## Phase 6: CLIと比較ツール

実装：

- `rp_demo`
- `rp_examples`
- C/C++出力をJSONなどの安定形式へ変換する比較モード
- sanitizerを含むCTest preset

表示用文字列をalgorithmの正しさ判定に使わない。比較用構造出力には少なくとも、

- graph vertex/red/gray count
- cycle countと各cycle長
- occurrence assignment
- unmatched occurrence
- validator結果
- gain

を含める。

## Phase 7: 性能確認と切替

計測項目：

- graph構築時間
- 1 trialあたりのBFS状態数と時間
- peak memory
- labelごとの最大重複数
- trialsによるgain改善

C++版が受け入れ条件を満たしたら、ルートREADMEの既定コマンドをC++版へ切り替える。
C版はすぐ削除せず `legacy/c/` またはrelease tagで保存する。

## 将来拡張

Random Packings移植後に別issue/文書として扱う。

1. 第5節gain：run、indel potential `lambda(C)`
2. 第4節GA：selection、crossover、mutation、elitism
3. implicit gray edges
4. parallel trials（各trialに独立seed streamを割り当てる）
5. biological dataset reader

