# Siqueira et al. (2024) 実装に向けた基盤整理

> **現状（2026-12）**：C実装は削除され、C++版（`include/genome/sequeira/`,
> `src/sequeira/`）に第3章Random Packings、第4章GA、第5章（gain、`REM_RUN`、
> RIDのAlgorithm 3）まで実装済み。RTIDと第6章の実験再現は未着手。
> 各主張のLean検証は `formal/Siqueira2024/` にある。以下はC実装時代の設計記録である。

## 1. 目的と結論

対象論文は、重複遺伝子と不均衡な遺伝子内容を持つ二つの符号付きゲノムを、
adjacency graph の alternating cycle packing によって対応付ける。現在の
`permutation` モジュールは「各値が一度だけ現れる順列」を前提としているため、
これを直接拡張して論文を実装するのは避ける。

実装は次の二層に分ける。

1. `srcs/` と `includes/` に、論文非依存の「符号付きゲノム列、出現回数、編集操作」を追加する。
2. `work/sequeira/` に、論文固有の「adjacency graph、cycle packing、RP、GA、距離計算」を追加する。

`work/sequeira/` のAPIとデータ構造が安定してから、再利用価値のある部分だけを
基盤ライブラリへ昇格させる。

## 2. 現在のライブラリとの差分

| 論文が必要とするもの | 現在の実装 | 判断 |
|---|---|---|
| 同じラベルが複数回現れる列 | `int *perm` は順列を前提 | 新しい `Genome` 型が必要 |
| `+` / `-` の向き | unsigned permutation のみ | 向きを独立フィールドで保持 |
| 二つのゲノムの長さが異なる | breakpoint graph は同じ要素集合を前提 | pair単位の処理が必要 |
| 挿入・削除 | なし | 可変長配列と編集操作が必要 |
| reversalで順序と符号を反転 | 配列の順序反転のみ | genome用reversalが必要 |
| transposition | 現行基盤にはなし | genome用操作が必要 |
| occurrence単位の対応 | `find_value` は最初の位置だけ返す | occurrence IDと索引が必要 |
| black/red/gray edgeとtwin | `Edge` は種類やtwinを持たない | 論文専用グラフ型が必要 |
| partial/complete packing | なし | packing専用状態と検証が必要 |
| run、indel potential、gain | なし | cycle解析が必要 |
| 再現可能な乱択 | 一部でグローバル`rand` | RNG状態を引数で渡す |

既存の `t_bp_graph` は、値が一意な一つの順列について黒辺と灰辺がそれぞれ
一意に決まる構造である。論文の adjacency graph では、同じラベルの全候補間に
gray edgeが存在し、red edgeとtwin制約もある。そのため `t_bp_graph` の拡張ではなく、
別の型として実装する。

## 3. 基盤データモデル

### 3.1 GeneとGenome

符号付き整数だけで遺伝子を表すと、`-0` を表現できず、番兵と通常ラベルの衝突も
起こりやすい。ラベルと向きを分ける。

```c
typedef enum e_gene_orientation
{
    GENE_FORWARD = 1,
    GENE_REVERSE = -1
}   t_gene_orientation;

typedef struct s_gene
{
    int                 label;
    t_gene_orientation  orientation;
}   t_gene;

typedef struct s_genome
{
    t_gene  *genes;
    int     len;
    int     capacity;
}   t_genome;
```

`t_genome` は実遺伝子だけを所有する。論文の `+0` と `+(M+1)` は配列へ実際に
追加せず、adjacency graph構築時に境界頂点として生成する。これにより、空ゲノム、
先頭への挿入、末尾への挿入を同じ規則で処理できる。

ラベルは正の整数、向きは必ず `GENE_FORWARD` または `GENE_REVERSE` とする。
外部ラベルが文字列の場合は、将来 `label table` で整数IDへ正規化する。

### 3.2 occurrence ID

重複遺伝子ではラベルだけで個体を識別できない。すべての内部処理は
`(genome side, position)` を occurrence ID として扱う。

```c
typedef enum e_genome_side
{
    GENOME_S,
    GENOME_P
}   t_genome_side;

typedef struct s_occurrence
{
    t_genome_side   side;
    int             position;
}   t_occurrence;
```

編集操作の後はpositionが変わるため、長期間保持する対応付けには連番の
`occurrence_id` を使い、positionとの対応表を再構築する。グラフ構築中の頂点は
このIDを保持する。

### 3.3 ラベル索引

ラベルの最大値に比例する配列は使わない。入力ラベルを昇順またはhash tableで
密なIDへ変換し、各ラベルについて次を保持する。

- SとPそれぞれの出現数
- occurrence IDの配列
- singleton / replica の判定
- `min(occ(S), occ(P))` 個の対応数
- `max(0, occ(S)-occ(P))` と逆方向の未対応数

最初はソート済み配列と二分探索で十分である。性能測定後にhash tableへ変更できる。

## 4. 基盤ライブラリに必要な関数

候補ファイルは `includes/genome.h`、`srcs/genome/genome.c`、
`srcs/genome/genome_edit.c`、`srcs/genome/genome_occurrence.c`、
`srcs/io/read_genome.c` とする。

### 4.1 所有権と基本操作（最優先）

```c
int     genome_init(t_genome *genome);
void    genome_destroy(t_genome *genome);
int     genome_reserve(t_genome *genome, int capacity);
int     genome_clone(const t_genome *src, t_genome *dst);
int     genome_assign(t_genome *dst, const t_gene *genes, int len);
int     genome_equal(const t_genome *a, const t_genome *b);
int     genome_validate(const t_genome *genome);
```

- `init` 済みオブジェクトだけを `destroy` できる契約にする。
- `clone` と `assign` はdeep copyとする。
- 長さ0を正常なゲノムとして扱う。
- 失敗時に出力オブジェクトを半端な状態にしない。
- メモリは既存規約どおり `xmalloc` / `xrealloc` / `xfree` に統一する。

### 4.2 入出力

```c
int genome_parse(const char *text, t_genome *out);
int genome_read_file(const char *path, t_genome *out);
int genome_fprint(FILE *stream, const t_genome *genome);
```

最低限 `+1 -2 -2 +3` を受理する。空白、改行、明示的な `+`、不正な符号、
ゼロ、整数overflow、空入力をテストする。番兵は入力させない。

### 4.3 出現回数とアルファベット

```c
int genome_count_label(const t_genome *genome, int label);
int genome_is_singleton(const t_genome *genome, int label);
int genome_collect_labels(const t_genome *genome, int **labels, int *count);
int genome_collect_occurrences(const t_genome *genome, int label,
        int **positions, int *count);
int genome_pair_build_catalog(const t_genome *s, const t_genome *p,
        t_gene_catalog *catalog);
void gene_catalog_destroy(t_gene_catalog *catalog);
```

`genome_pair_build_catalog` が、以降のグラフ構築とpacking検証の共通入力になる。

### 4.4 編集操作

範囲はすべて0始まりの半開区間 `[first, last)` に統一する。

```c
int genome_reverse(t_genome *genome, int first, int last);
int genome_transpose(t_genome *genome, int first, int middle, int last);
int genome_insert(t_genome *genome, int position,
        const t_gene *segment, int segment_len);
int genome_delete(t_genome *genome, int first, int last,
        t_genome *deleted_segment);
```

意味は次のとおり。

- `reverse([i,j))`: 区間の順序を反転し、各遺伝子の向きも反転する。
- `transpose(i,j,k)`: `[i,j)` と `[j,k)` を交換する。
- `insert(position,Q)`: `position` の直前へQを挿入する。
- `delete([i,j))`: 区間を削除する。必要なら削除列を返す。

`position == 0` は先頭、`position == len` は末尾への挿入であり、どちらも正常系とする。
`delete([0,len))` による空列も許可する。空区間の操作をno-opとして許すかエラーに
するかは最初に統一し、推奨はno-opである。

### 4.5 操作の記録と再生

論文のAlgorithm 3は、操作列を逆順にし、挿入を削除へ変換する必要がある。
配列を直接変更する関数だけでは不足する。

```c
typedef enum e_genome_op_type
{
    GENOME_OP_REVERSAL,
    GENOME_OP_TRANSPOSITION,
    GENOME_OP_INSERTION,
    GENOME_OP_DELETION
}   t_genome_op_type;

int genome_apply_operation(t_genome *genome, const t_genome_op *op);
int genome_invert_operation(const t_genome_op *op, t_genome_op *inverse);
int genome_apply_operations(t_genome *genome, const t_genome_op_list *ops);
int genome_operation_list_reverse_invert(const t_genome_op_list *src,
        t_genome_op_list *dst);
```

insertion/deletion操作は対象segmentを所有する。所有権を曖昧にしないため、操作列への
追加時にdeep copyする。

## 5. 論文固有のadjacency graph

### 5.1 専用型が必要な理由

既存の `Edge` は `from`、`to`、`cost` だけで、次を表現できない。

- black / red / gray の辺種別
- S由来かP由来か
- gene occurrenceと二つのextremity
- red edgeおよびgray edgeのtwin関係
- packingで選択済み、禁止、未決定の状態

`work/sequeira/adjacency_graph.h` に専用型を置く。既存の汎用 `Vertex` / `Edge` を
変更すると他モジュールへの影響が大きいため、初期実装では流用しない。

### 5.2 推奨表現

各通常遺伝子occurrenceから二つのextremity頂点を作る。各ゲノムにはさらに左右の
境界頂点を一つずつ作る。長さ `n` のゲノムの頂点数は `2n + 2` である。

```c
typedef enum e_ag_edge_type
{
    AG_EDGE_BLACK,
    AG_EDGE_RED,
    AG_EDGE_GRAY
}   t_ag_edge_type;

typedef struct s_ag_vertex
{
    int             id;
    t_genome_side   side;
    int             occurrence_id;
    int             signed_extremity;
    int             twin_vertex;
    int             black_edge;
}   t_ag_vertex;

typedef struct s_ag_edge
{
    int             id;
    int             u;
    int             v;
    t_ag_edge_type  type;
    int             twin_edge;
}   t_ag_edge;
```

番兵は通常ラベルに偽装せず、`occurrence_id` の予約値またはvertex kindで区別する。
これにより、入力ラベルがたまたま `M+1` でも衝突しない。

必要関数は次のとおり。

```c
int  adjacency_graph_build(const t_genome *s, const t_genome *p,
        t_adjacency_graph *graph);
void adjacency_graph_destroy(t_adjacency_graph *graph);
int  adjacency_graph_validate(const t_adjacency_graph *graph);
int  adjacency_graph_gray_candidates(const t_adjacency_graph *graph,
        int vertex, const int **edge_ids, int *count);
```

gray edge数は同ラベルの出現数の積に比例する。大規模入力で問題になれば、全gray edgeを
実体化せず、ラベル索引から候補を列挙する方式へ移行する。最初は正しさを優先して
実体化してよいが、計測可能にしておく。

## 6. correspondenceとcycle packing

完全なpackingは、各ラベルについて `min(occ(label,S), occ(label,P))` 組のoccurrenceを
一対一対応させ、余剰occurrenceをred edgeで未対応として扱う。この対応を独立した
成果物として保持すると、距離アルゴリズムへ渡しやすい。

```c
int correspondence_init(t_correspondence *map,
        const t_gene_catalog *catalog);
int correspondence_pair(t_correspondence *map, int s_occurrence,
        int p_occurrence);
int correspondence_mark_unmatched(t_correspondence *map,
        t_genome_side side, int occurrence);
int correspondence_validate(const t_correspondence *map,
        const t_gene_catalog *catalog, int require_complete);
```

packingは選ばれたgray/red edge、被覆頂点、cycle一覧を持つ。

```c
int  packing_init(t_cycle_packing *packing, const t_adjacency_graph *graph);
void packing_destroy(t_cycle_packing *packing);
int  packing_clone(const t_cycle_packing *src, t_cycle_packing *dst);
int  packing_is_partial_valid(const t_cycle_packing *packing);
int  packing_is_complete(const t_cycle_packing *packing);
int  packing_can_add_cycle(const t_cycle_packing *packing,
        const t_alternating_cycle *cycle);
int  packing_add_cycle(t_cycle_packing *packing,
        const t_alternating_cycle *cycle);
int  packing_remove_cycle(t_cycle_packing *packing, int cycle_id);
int  packing_extract_correspondence(const t_cycle_packing *packing,
        t_correspondence *map);
```

検証関数は少なくとも次を検査する。

1. completeなら全頂点がちょうど一つのcycleに属する。
2. cycle内でblackとgray/redが交互に現れる。
3. gray edgeを選んだ場合、そのtwinもpacking内に存在する。
4. 同じoccurrenceが異なる相手へ対応しない。
5. 各ラベルのred edge数が両ゲノムの出現数差と一致する。
6. partialでは上記の上限を超えず、未決定部分を完成できる。

## 7. cycle解析と評価関数

```c
int cycle_count_runs(const t_cycle_packing *packing, int cycle_id);
int cycle_indel_potential(const t_cycle_packing *packing, int cycle_id);
int packing_indel_potential(const t_cycle_packing *packing);
int packing_gain(const t_cycle_packing *packing);
int packing_find_runs(const t_cycle_packing *packing, t_run_list *runs);
```

論文の評価値は次である。

```text
lambda(C) = ceil((runs(C) + 1) / 2),  runs(C) > 0
            0,                         otherwise

gain(H) = number_of_cycles(H) - sum(lambda(C))
```

runは「一方のゲノムに属するred edgeだけを含む極大path」であり、単なる連続した
red edge数ではない。cycle上の向きと始点に依存しないことをテストする。

## 8. RPとGAに必要な関数

乱数seedを外部から渡し、テストと実験を再現可能にする。

```c
int bfs_pack_complete(const t_adjacency_graph *graph,
        t_cycle_packing *partial, t_rng *rng);
int random_packings(const t_adjacency_graph *graph, int trials,
        t_gain_fn gain, t_rng *rng, t_cycle_packing *best);

int packing_crossover(const t_cycle_packing *a,
        const t_cycle_packing *b, t_rng *rng, t_cycle_packing *child);
int packing_mutate(t_cycle_packing *packing, double rate, t_rng *rng);
int packing_tournament_select(const t_population *population,
        t_gain_fn gain, t_rng *rng);
int genetic_packings(const t_adjacency_graph *graph,
        const t_ga_params *params, t_gain_fn gain, t_rng *rng,
        t_cycle_packing *best);
```

`bfs_pack_complete` は空packingだけでなく、crossoverやmutation後のpartial packingも
完成できなければならない。ここがRPとGAの共通中核になる。

## 9. 距離計算層

packingから得た対応を使って、対応する各occurrenceへ一意な新ラベルを割り当てる。
未対応occurrenceにも衝突しない一意ラベルを割り当てる。これにより重複のない二つの
符号付き文字列へ変換できる。

```c
int relabel_from_correspondence(const t_genome *s, const t_genome *p,
        const t_correspondence *map, t_genome *unique_s,
        t_genome *unique_p);
int remove_run(t_distance_state *state, int run_id,
        t_genome_op *produced_insertion);
int distance_remove_all_runs(t_distance_state *state,
        t_genome_op_list *s_ops, t_genome_op_list *p_ops);
int distance_algorithm(const t_genome *s, const t_genome *p,
        const t_cycle_packing *packing, t_rearrangement_solver solver,
        t_genome_op_list *result);
```

`remove_run` は論文の `REM_RUN` に対応する。cycleをたどる方向から挿入列Qの順序と
各遺伝子の符号を決めるため、graph/cycleの向きを明示的に扱う必要がある。

最後に必要となる `solver` は、重複がなく共通遺伝子だけを持つ符号付きゲノムを対象に
する。現在の `permutation` と `t_bp_graph` はunsignedかつ単一順列基準なので、そのまま
RID/RTIDのsolverにはならない。次のどちらかを別タスクとして実装する。

- RID: signed reversalのexact solver、または検証用の小規模探索solver
- RTID: signed reversal + transpositionの近似solver

packing実装の正しさと距離solverの正しさを混ぜないため、solverは関数ポインタで注入する。

## 10. テスト計画

### 10.1 Genome単体テスト

- 空列、1要素、重複あり、全要素が同じラベル
- `+1 -2 -2 +1` のparse/print round trip
- reversalで順序と全符号が反転する
- 先頭・中央・末尾へのinsert
- 先頭・中央・末尾・全体のdelete
- `insert` と逆の`delete`で元へ戻る
- transpositionの境界 (`i=0`, `k=len`)
- 不正範囲が入力を変更しない

### 10.2 occurrence/catalogテスト

- SとPで出現数が等しい
- Sだけに存在、Pだけに存在
- 両方にあるが個数が異なる
- orientationが異なっても同じラベルとして数える
- 疎な大きいラベルでも巨大配列を確保しない

### 10.3 adjacency graphテスト

- 空列同士、空列対非空列
- 論文Fig. 1のSとP
- 各頂点のblack edgeがちょうど一つ
- 通常occurrenceのred edgeがちょうど一つ
- gray候補は同じsigned extremityだけを結ぶ
- gray twinが正しく相互参照される

### 10.4 packingテスト

- ラベルが一意で内容も等しい場合、packingが一意
- 重複ラベルで複数の対応候補が存在する
- unequal countで余剰分だけred edgeが選ばれる
- 壊れたtwin、重複対応、過剰red edgeをvalidatorが拒否する
- RP/GAの出力は常にcompleteかつvalid
- 同seedで同じpackingを返す

### 10.5 距離・操作列テスト

- Algorithm 3の結果操作列をSへ適用するとPになる
- 先頭または末尾だけにあるblockをindelで処理できる
- P側で作ったinsertionを逆順のdeletionへ正しく変換できる
- Fig. 5の `REM_RUN` を再現する

小さい入力では、全occurrence対応を列挙するoracleを作り、RP/GAのpackingのgainが
理論上の最大値を超えないこと、validatorが全列挙結果を受理することを確認する。

## 11. 実装順

### Phase 0: 既存基盤の健全化

- 現在失敗しているテストビルドを直し、変更前baselineを通す。
- `ft_strtrim` のraw `malloc` / `strdup` と `xmalloc` の混在を解消する。
- 新規モジュール追加前にメモリカウンタを信頼できる状態にする。

### Phase 1: Genome基盤

- `t_gene` / `t_genome`
- parse/print、clone、validate
- occurrence/catalog
- reversal/transposition/insertion/deletion
- 操作列と逆操作

ここまでを `srcs/` に入れ、独立した基盤テストを通す。

### Phase 2: Adjacency graphとvalidator

- 論文専用graph構築
- correspondence
- complete packingの手動構築
- cycle/run/lambda/gain
- Fig. 1とFig. 2をfixture化

### Phase 3: Random Packings

- partial packing
- 制約付きalternating BFS
- `BFS_PACK`
- 複数trialとbest選択

### Phase 4: Genetic Algorithm

- population、tournament selection
- crossover、mutation、elitism
- seed固定実験と性能計測

### Phase 5: 距離への適用

- correspondenceによる一意ラベル化
- run除去と操作列変換
- 基礎rearrangement solverの注入
- RID/RTIDのend-to-end検証

## 12. 最初の実装単位

最初の変更はPhase 1だけに限定するのが安全である。具体的には以下を一つの単位とする。

1. `includes/genome.h` と `srcs/genome/` を追加する。
2. `Genome` の所有権、parse、occurrence、四つの編集操作を実装する。
3. `tests/test_genome.c` を追加する。
4. 空列と先頭／末尾indelを含むテストを通す。

この段階ではadjacency graphを実装しない。文字列モデルと編集操作が安定すれば、
論文固有コードを作り直さずに済む。

## 13. 現時点で確認できた既存問題

調査時点では `make` は成功するが、`make -C tests run` は
`tests/test_matrix.c` の途中で改行された文字列リテラルによりコンパイルに失敗する。
この問題は本計画とは独立だが、Phase 0で解消し、既存機能の回帰を検出できる状態に
してから新規コードへ進む必要がある。

