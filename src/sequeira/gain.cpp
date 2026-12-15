#include "genome/sequeira/gain.hpp"

#include <stdexcept>
#include <vector>

namespace genome::sequeira {

std::size_t CycleRunCount(const CyclePacking& packing,
                          const AlternatingCycle& cycle) {
    const AdjacencyGraph& graph = packing.GetGraph();
    std::vector<GenomeSide> red_sides;
    for (std::size_t i = 1; i < cycle.vertices.size(); i += 2) {
        const std::optional<EdgeId> selected =
            packing.SelectedEdge(cycle.vertices[i]);
        if (!selected) {
            throw std::invalid_argument("cycle vertex has no selected edge");
        }
        const Edge& edge = graph.GetEdge(*selected);
        if (edge.kind == EdgeKind::kRed) {
            red_sides.push_back(edge.side);
        }
    }
    if (red_sides.empty()) {
        return 0;
    }
    std::size_t changes = 0;
    for (std::size_t i = 0; i < red_sides.size(); ++i) {
        changes += red_sides[i] != red_sides[(i + 1) % red_sides.size()];
    }
    return changes == 0 ? 1 : changes;
}

std::size_t TotalIndelPotential(const CyclePacking& packing) {
    std::size_t total = 0;
    for (const AlternatingCycle& cycle : packing.Cycles()) {
        total += IndelPotential(CycleRunCount(packing, cycle));
    }
    return total;
}

int IndelPotentialGain(const CyclePacking& packing) {
    return static_cast<int>(packing.Cycles().size()) -
           static_cast<int>(TotalIndelPotential(packing));
}

}  // namespace genome::sequeira
