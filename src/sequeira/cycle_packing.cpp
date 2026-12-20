#include "genome/sequeira/cycle_packing.hpp"

#include <map>
#include <stdexcept>
#include <utility>

namespace genome::sequeira {

CyclePacking::CyclePacking(const AdjacencyGraph& graph)
    : graph_(&graph),
      selected_alt_(graph.VertexCount()),
      covered_(graph.VertexCount(), false) {
    if (!graph.IsValid()) {
        throw std::invalid_argument("packing requires a valid graph");
    }
}

bool CyclePacking::IsComplete() const noexcept {
    for (const bool covered : covered_) {
        if (!covered) {
            return false;
        }
    }
    return true;
}

std::optional<EdgeId> CyclePacking::SelectedEdge(VertexId vertex_id) const {
    return selected_alt_.at(vertex_id.value);
}

std::size_t CyclePacking::SelectedRedCount() const noexcept {
    std::size_t count = 0;
    for (std::size_t i = 0; i < graph_->EdgeCount(); ++i) {
        const Edge& candidate = graph_->GetEdge(EdgeId{i});
        if (candidate.kind == EdgeKind::kRed &&
            selected_alt_[candidate.u.value] == candidate.id) {
            ++count;
        }
    }
    return count;
}

namespace {

std::size_t SelectedRedFor(const CyclePacking& packing,
                           GenomeSide side,
                           int label) {
    std::size_t count = 0;
    const AdjacencyGraph& graph = packing.GetGraph();
    for (std::size_t i = 0; i < graph.EdgeCount(); ++i) {
        const Edge& candidate = graph.GetEdge(EdgeId{i});
        if (candidate.kind == EdgeKind::kRed && candidate.side == side &&
            candidate.label == label &&
            packing.SelectedEdge(candidate.u) == candidate.id) {
            ++count;
        }
    }
    return count;
}

bool Validate(const CyclePacking& packing, bool require_complete) {
    const AdjacencyGraph& graph = packing.GetGraph();
    for (std::size_t i = 0; i < graph.VertexCount(); ++i) {
        const VertexId vertex_id{i};
        const std::optional<EdgeId> selected = packing.SelectedEdge(vertex_id);
        if (!selected) {
            if (packing.IsComplete()) {
                return false;
            }
            continue;
        }
        if (selected->value >= graph.EdgeCount()) {
            return false;
        }
        VertexId other{0};
        try {
            other = graph.Other(*selected, vertex_id);
        } catch (const std::invalid_argument&) {
            return false;
        }
        if (packing.SelectedEdge(other) != selected) {
            return false;
        }
        const Edge& candidate = graph.GetEdge(*selected);
        if (candidate.kind == EdgeKind::kGray && candidate.twin) {
            const Edge& twin = graph.GetEdge(*candidate.twin);
            if (packing.SelectedEdge(twin.u) != twin.id ||
                packing.SelectedEdge(twin.v) != twin.id) {
                return false;
            }
        }
    }

    // (selected red edges, quota) per (genome, label), in one pass.
    std::map<std::pair<GenomeSide, int>, std::pair<std::size_t, std::size_t>>
        red_usage;
    for (std::size_t i = 0; i < graph.EdgeCount(); ++i) {
        const Edge& candidate = graph.GetEdge(EdgeId{i});
        if (candidate.kind != EdgeKind::kRed) {
            continue;
        }
        auto& [count, limit] = red_usage[{candidate.side, candidate.label}];
        limit = candidate.red_limit;
        count += packing.SelectedEdge(candidate.u) == candidate.id;
    }
    for (const auto& [key, usage] : red_usage) {
        const auto& [count, limit] = usage;
        if (count > limit || (require_complete && count != limit)) {
            return false;
        }
    }

    std::vector<bool> seen(graph.VertexCount(), false);
    for (const AlternatingCycle& cycle : packing.Cycles()) {
        if (cycle.vertices.size() < 2 || cycle.vertices.size() % 2 != 0) {
            return false;
        }
        for (std::size_t i = 0; i < cycle.vertices.size(); ++i) {
            const VertexId a = cycle.vertices[i];
            const VertexId b = cycle.vertices[(i + 1) % cycle.vertices.size()];
            if (a.value >= graph.VertexCount() ||
                b.value >= graph.VertexCount() || seen[a.value]) {
                return false;
            }
            seen[a.value] = true;
            if (i % 2 == 0) {
                if (graph.GetVertex(a).black_neighbor != b) {
                    return false;
                }
            } else {
                const std::optional<EdgeId> selected = packing.SelectedEdge(a);
                if (!selected || graph.Other(*selected, a) != b) {
                    return false;
                }
            }
        }
    }
    for (std::size_t i = 0; i < graph.VertexCount(); ++i) {
        const bool covered =
            packing.SelectedEdge(VertexId{i}).has_value() && seen[i];
        if (seen[i] != covered || (require_complete && !seen[i])) {
            return false;
        }
    }
    return true;
}

}  // namespace

bool CyclePacking::IsValidPartial() const {
    if (graph_ == nullptr || selected_alt_.size() != graph_->VertexCount() ||
        covered_.size() != graph_->VertexCount()) {
        return false;
    }
    const bool valid = Validate(*this, false);
    if (!valid) {
        return false;
    }
    std::vector<bool> seen(graph_->VertexCount(), false);
    for (const AlternatingCycle& cycle : cycles_) {
        for (const VertexId id : cycle.vertices) {
            seen[id.value] = true;
        }
    }
    return seen == covered_;
}

bool CyclePacking::IsValidComplete() const {
    return IsComplete() && IsValidPartial() && Validate(*this, true);
}

std::optional<OccurrenceIndex> CyclePacking::Partner(
    GenomeSide side, OccurrenceIndex occurrence) const {
    if (occurrence.value >= graph_->GenomeSize(side)) {
        throw std::out_of_range("occurrence index out of range");
    }
    for (std::size_t i = 0; i < graph_->VertexCount(); ++i) {
        const Vertex& vertex = graph_->GetVertex(VertexId{i});
        if (vertex.kind != VertexKind::kGene || vertex.side != side ||
            vertex.occurrence != occurrence) {
            continue;
        }
        const std::optional<EdgeId> selected = selected_alt_[i];
        if (!selected || graph_->GetEdge(*selected).kind == EdgeKind::kRed) {
            return std::nullopt;
        }
        const Vertex& other =
            graph_->GetVertex(graph_->Other(*selected, vertex.id));
        if (other.kind != VertexKind::kGene || !other.occurrence) {
            throw std::logic_error("gene occurrence matched to a boundary");
        }
        return other.occurrence;
    }
    throw std::logic_error("occurrence has no vertex");
}

bool CyclePacking::TryAddCycle(const CyclePacking& source,
                               std::size_t index) {
    if (source.graph_ != graph_) {
        throw std::invalid_argument("cycle belongs to another graph");
    }
    const AlternatingCycle& cycle = source.cycles_.at(index);
    for (const VertexId vertex : cycle.vertices) {
        if (covered_.at(vertex.value)) {
            return false;
        }
    }
    std::map<std::size_t, EdgeId> pending;
    std::map<std::pair<GenomeSide, int>, std::size_t> new_red;
    const auto reserve = [&](VertexId vertex, EdgeId edge) {
        const std::optional<EdgeId> current = selected_alt_[vertex.value];
        if (current && *current != edge) {
            return false;
        }
        const auto [it, inserted] = pending.emplace(vertex.value, edge);
        return inserted || it->second == edge;
    };
    for (std::size_t i = 1; i < cycle.vertices.size(); i += 2) {
        const std::optional<EdgeId> selected =
            source.selected_alt_[cycle.vertices[i].value];
        if (!selected) {
            throw std::logic_error("source cycle has an unselected vertex");
        }
        const Edge& edge = graph_->GetEdge(*selected);
        if (!reserve(edge.u, edge.id) || !reserve(edge.v, edge.id)) {
            return false;
        }
        if (edge.kind == EdgeKind::kRed) {
            ++new_red[{edge.side, edge.label}];
            if (SelectedRedFor(*this, edge.side, edge.label) +
                    new_red[{edge.side, edge.label}] >
                edge.red_limit) {
                return false;
            }
        } else if (edge.twin) {
            const Edge& twin = graph_->GetEdge(*edge.twin);
            if (!reserve(twin.u, twin.id) || !reserve(twin.v, twin.id)) {
                return false;
            }
        }
    }
    for (const auto& [vertex, edge] : pending) {
        selected_alt_[vertex] = edge;
    }
    for (const VertexId vertex : cycle.vertices) {
        covered_[vertex.value] = true;
    }
    cycles_.push_back(cycle);
#ifdef GENOME_CHECK_PACKING_STEPS
    // O(graph) per added cycle: on in the sanitizer build only.  Complete()
    // always checks the finished packing.
    if (!IsValidPartial()) {
        throw std::logic_error("TryAddCycle violated packing invariants");
    }
#endif
    return true;
}

int CycleCountGain(const CyclePacking& packing) noexcept {
    return static_cast<int>(packing.Cycles().size());
}

}  // namespace genome::sequeira
