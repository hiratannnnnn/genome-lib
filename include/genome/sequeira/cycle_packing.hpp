#ifndef GENOME_SEQUEIRA_CYCLE_PACKING_HPP
#define GENOME_SEQUEIRA_CYCLE_PACKING_HPP

#include <optional>
#include <span>
#include <vector>

#include "genome/sequeira/adjacency_graph.hpp"

namespace genome::sequeira {

struct AlternatingCycle {
    std::vector<VertexId> vertices;

    friend bool operator==(const AlternatingCycle&,
                           const AlternatingCycle&) = default;
};

class RandomPackingGenerator;

class CyclePacking {
public:
    explicit CyclePacking(const AdjacencyGraph& graph);

    [[nodiscard]] bool IsValidPartial() const;
    [[nodiscard]] bool IsValidComplete() const;
    [[nodiscard]] bool IsComplete() const noexcept;
    [[nodiscard]] std::span<const AlternatingCycle> Cycles() const noexcept {
        return cycles_;
    }
    [[nodiscard]] std::optional<OccurrenceIndex> Partner(
        GenomeSide side, OccurrenceIndex occurrence) const;
    [[nodiscard]] std::size_t SelectedRedCount() const noexcept;
    [[nodiscard]] std::optional<EdgeId> SelectedEdge(VertexId vertex) const;
    [[nodiscard]] bool IsCovered(VertexId vertex) const {
        return covered_.at(vertex.value);
    }
    [[nodiscard]] const AdjacencyGraph& GetGraph() const noexcept {
        return *graph_;
    }

    // Adds cycle `index` of `source` (a packing of the same graph) together
    // with its alternating edges and gray-twin reservations, if the result is
    // still a valid partial packing.  Returns false and leaves this packing
    // unchanged otherwise.  Used by the crossover and mutation of the GA.
    bool TryAddCycle(const CyclePacking& source, std::size_t index);

private:
    friend class RandomPackingGenerator;

    const AdjacencyGraph* graph_;
    std::vector<AlternatingCycle> cycles_;
    std::vector<std::optional<EdgeId>> selected_alt_;
    std::vector<bool> covered_;
};

[[nodiscard]] int CycleCountGain(const CyclePacking& packing) noexcept;

}  // namespace genome::sequeira

#endif
