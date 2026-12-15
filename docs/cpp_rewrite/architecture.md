# C++版アーキテクチャ案

## ディレクトリ構成

C版を動かしたまま比較できるよう、移植期間中は `cpp/` に隔離する。

```text
cpp/
├── CMakeLists.txt
├── include/genome/
│   ├── core/gene.hpp
│   ├── core/genome.hpp
│   └── sequeira/
│       ├── adjacency_graph.hpp
│       ├── cycle_packing.hpp
│       └── random_packings.hpp
├── src/
│   ├── core/genome.cpp
│   └── sequeira/
│       ├── adjacency_graph.cpp
│       ├── cycle_packing.cpp
│       └── random_packings.cpp
├── apps/
│   ├── rp_demo.cpp
│   └── rp_examples.cpp
└── tests/
    ├── genome_test.cpp
    ├── adjacency_graph_test.cpp
    ├── cycle_packing_test.cpp
    └── random_packings_test.cpp
```

移植完了まではC版の `includes/`, `srcs/`, `work/sequeira/` を変更せず比較に使う。

## 依存方向

```text
apps/tests
    ↓
sequeira::RandomPackings
    ↓
sequeira::CyclePacking
    ↓
sequeira::AdjacencyGraph
    ↓
genome::Genome / genome::Gene
```

- `core` は論文固有の型を参照しない。
- `AdjacencyGraph` は入力Genomeを所有しない。構築時に必要情報を値として取り込む。
- `CyclePacking` は対応するgraphより長生きしない。初期実装では `const AdjacencyGraph&`
  を保持し、コピー・moveの契約をテストする。
- 表示処理はアルゴリズム本体から分離する。

## 推奨する主要型

```cpp
namespace genome {

enum class Orientation : std::int8_t { kReverse = -1, kForward = 1 };

struct Gene {
    int label;
    Orientation orientation;
};

class Genome {
public:
    static Genome Parse(std::string_view text);
    explicit Genome(std::vector<Gene> genes);

    [[nodiscard]] std::span<const Gene> Genes() const noexcept;
    [[nodiscard]] std::size_t Size() const noexcept;
    [[nodiscard]] std::size_t CountLabel(int label) const;

private:
    std::vector<Gene> genes_;
};

} // namespace genome
```

`Gene` はラベルと向きを分ける。負の整数へ符号を埋め込んだまま内部表現にしない。
ラベル0は予約し、通常遺伝子として受理しない。境界はGeneとして格納しない。

IDは整数aliasだけにせず、取り違えを防ぐ小さな型にする。

```cpp
struct VertexId { std::size_t value; };
struct EdgeId { std::size_t value; };
struct OccurrenceIndex { std::size_t value; };

enum class GenomeSide { s, p };
enum class VertexKind { gene, left_boundary, right_boundary };
enum class EdgeKind { red, gray };
```

black edgeは各vertexに一意なので、C参照実装と同じく `black_neighbor` として保持できる。
red/gray edgeは候補集合としてvectorへ保持する。

## AdjacencyGraph

`AdjacencyGraph` のconstructorまたはfactoryは、完全に構築・検証されたgraphだけを返す。

```cpp
class AdjacencyGraph {
public:
    static AdjacencyGraph build(const Genome& s, const Genome& p);

    [[nodiscard]] const Vertex& vertex(VertexId id) const;
    [[nodiscard]] const Edge& edge(EdgeId id) const;
    [[nodiscard]] std::span<const EdgeId> incident_alt_edges(VertexId id) const;
    [[nodiscard]] bool valid() const noexcept;
};
```

C版は探索時に全edgeを走査している。C++版ではvertexごとのred/gray incidenceを構築し、
BFSの候補取得を局所化する。gray edge自体は初期版では明示的に生成する。

## CyclePacking

```cpp
class CyclePacking {
public:
    explicit CyclePacking(const AdjacencyGraph& graph);

    [[nodiscard]] bool IsValidPartial() const;
    [[nodiscard]] bool IsValidComplete() const;
    [[nodiscard]] bool IsComplete() const noexcept;
    [[nodiscard]] std::span<const AlternatingCycle> Cycles() const noexcept;
    [[nodiscard]] std::optional<OccurrenceIndex>
        Partner(GenomeSide side, OccurrenceIndex occurrence) const;
};
```

`Partner()` の `nullopt` は正しい未対応/redを意味する。不正なoccurrence indexは
`std::out_of_range` とし、「未対応」と「入力エラー」を同じ値で返さない。

packingの更新は外部へ任意公開しない。`BfsPackBuilder` をfriendまたは内部helperとし、
cycle追加時にtwin予約とred quotaを同時に更新する。

## Random Packings

```cpp
using GainFunction = std::function<int(const CyclePacking&)>;

struct RandomPackingOptions {
    std::size_t trials{100};
};

class RandomPackingGenerator {
public:
    RandomPackingGenerator(const AdjacencyGraph& graph,
                           std::mt19937_64& rng,
                           GainFunction gain = CycleCountGain);

    [[nodiscard]] CyclePacking Run(RandomPackingOptions options) const;
    void Complete(CyclePacking& partial) const;
};
```

RNGを内部でseedしない。CLIだけがseedを受け取りengineを作る。これによりテストは
engineの状態を明示でき、将来GAでも同じ方針を使える。

## エラー処理

- CLI入力不正：例外をcatchし、stderrへ理由を出して非0終了
- programmer error（範囲外IDなど）：`std::out_of_range` またはassert
- 正常な「相手なし」：`std::optional` の `nullopt`
- allocation failure：`std::bad_alloc` を伝播
- BFSが理論上完成可能なpackingを完成できない：独自 `PackingError`

boolや `-1/-2` に複数の意味を持たせない。

## 表示

表示は `operator<<` または専用formatterに置き、algorithm classへprintfを入れない。
最低限、現在のC版と同じ次を表示できるようにする。

- `S[i]=gene <-> P[j]=gene` の対応表
- unmatched/red occurrence
- cycleごとの一行表示
- `B`, `G`, `R` の辺種別
- validator結果とgain

