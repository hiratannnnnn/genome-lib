#include "genome/sequeira/random_packings.hpp"

#include <algorithm>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace genome::sequeira {

namespace {

struct SearchPath {
    std::vector<VertexId> vertices;
    std::vector<EdgeId> alt_edges;
};

bool PathHasVertex(const SearchPath& path, VertexId vertex) {
    return std::find(path.vertices.begin(), path.vertices.end(), vertex) !=
           path.vertices.end();
}

std::optional<EdgeId> PathPlannedEdge(const SearchPath& path,
                                      const AdjacencyGraph& graph,
                                      VertexId vertex) {
    for (const EdgeId id : path.alt_edges) {
        const Edge& edge = graph.GetEdge(id);
        if (edge.u == vertex || edge.v == vertex) {
            return id;
        }
        if (edge.kind == EdgeKind::kGray && edge.twin) {
            const Edge& twin = graph.GetEdge(*edge.twin);
            if (twin.u == vertex || twin.v == vertex) {
                return twin.id;
            }
        }
    }
    return std::nullopt;
}

std::optional<EdgeId> EffectiveEdge(const CyclePacking& packing,
                                    const SearchPath& path,
                                    VertexId vertex) {
    const std::optional<EdgeId> selected = packing.SelectedEdge(vertex);
    return selected ? selected
                    : PathPlannedEdge(path, packing.GetGraph(), vertex);
}

bool VertexAccepts(const CyclePacking& packing,
                   const SearchPath& path,
                   VertexId vertex,
                   EdgeId edge) {
    const std::optional<EdgeId> selected = EffectiveEdge(packing, path, vertex);
    return !selected || *selected == edge;
}

std::size_t PathRedCount(const SearchPath& path,
                         const AdjacencyGraph& graph,
                         GenomeSide side,
                         int label) {
    std::size_t count = 0;
    for (const EdgeId id : path.alt_edges) {
        const Edge& edge = graph.GetEdge(id);
        count += edge.kind == EdgeKind::kRed && edge.side == side &&
                 edge.label == label;
    }
    return count;
}

// Selected red edges of the packing per (side, label).  The packing does not
// change while FindCycle searches, so this is counted once per search instead
// of scanning every edge at each red-edge test.
using RedCounts = std::map<std::pair<GenomeSide, int>, std::size_t>;

RedCounts PackingRedCounts(const CyclePacking& packing) {
    RedCounts counts;
    const AdjacencyGraph& graph = packing.GetGraph();
    for (std::size_t i = 0; i < graph.EdgeCount(); ++i) {
        const Edge& edge = graph.GetEdge(EdgeId{i});
        if (edge.kind == EdgeKind::kRed &&
            packing.SelectedEdge(edge.u) == edge.id) {
            ++counts[{edge.side, edge.label}];
        }
    }
    return counts;
}

bool CanSelectEdge(const CyclePacking& packing,
                   const RedCounts& red_counts,
                   const SearchPath& path,
                   EdgeId edge_id) {
    const AdjacencyGraph& graph = packing.GetGraph();
    const Edge& edge = graph.GetEdge(edge_id);
    if (!VertexAccepts(packing, path, edge.u, edge_id) ||
        !VertexAccepts(packing, path, edge.v, edge_id)) {
        return false;
    }
    if (edge.kind == EdgeKind::kRed) {
        const auto found = red_counts.find({edge.side, edge.label});
        const std::size_t selected =
            found == red_counts.end() ? 0 : found->second;
        return selected + PathRedCount(path, graph, edge.side, edge.label) <
               edge.red_limit;
    }
    if (!edge.twin) {
        return true;
    }
    const Edge& twin = graph.GetEdge(*edge.twin);
    return VertexAccepts(packing, path, twin.u, twin.id) &&
           VertexAccepts(packing, path, twin.v, twin.id);
}

std::vector<EdgeId> CandidateEdges(const CyclePacking& packing,
                                   const SearchPath& path,
                                   VertexId vertex) {
    if (const std::optional<EdgeId> required =
            EffectiveEdge(packing, path, vertex)) {
        return {*required};
    }
    const std::span<const EdgeId> incident =
        packing.GetGraph().IncidentAltEdges(vertex);
    return {incident.begin(), incident.end()};
}

std::optional<SearchPath> ExpandPath(const CyclePacking& packing,
                                     const SearchPath& path,
                                     EdgeId edge_id,
                                     bool& closed) {
    const AdjacencyGraph& graph = packing.GetGraph();
    const VertexId current = path.vertices.back();
    const VertexId other = graph.Other(edge_id, current);
    const VertexId start = path.vertices.front();
    if (packing.IsCovered(other) ||
        (other != start && PathHasVertex(path, other))) {
        return std::nullopt;
    }
    SearchPath next = path;
    next.alt_edges.push_back(edge_id);
    closed = other == start;
    if (closed) {
        return next;
    }
    const VertexId after_black = graph.GetVertex(other).black_neighbor;
    if (packing.IsCovered(after_black) || PathHasVertex(path, after_black)) {
        return std::nullopt;
    }
    next.vertices.push_back(other);
    next.vertices.push_back(after_black);
    return next;
}

// Breadth-first search for an alternating cycle through `start`.  With
// `once_per_level`, a vertex is entered at most once per BFS level (as in the
// authors' implementation, `vizited_in_level`), which bounds each level by
// the number of vertices; without it every simple path is kept, which grows
// exponentially when labels have many copies.
std::optional<SearchPath> FindCycleWith(const CyclePacking& packing,
                                        VertexId start,
                                        std::mt19937_64& rng,
                                        bool once_per_level) {
    SearchPath initial{
        {start, packing.GetGraph().GetVertex(start).black_neighbor}, {}};
    const RedCounts red_counts = PackingRedCounts(packing);
    const AdjacencyGraph& graph = packing.GetGraph();
    std::vector<bool> entered(graph.VertexCount(), false);
    std::size_t entered_level = 0;
    std::deque<SearchPath> queue;
    queue.push_back(std::move(initial));
    while (!queue.empty()) {
        SearchPath path = std::move(queue.front());
        queue.pop_front();
        if (path.alt_edges.size() + 1 != entered_level) {
            entered_level = path.alt_edges.size() + 1;
            std::fill(entered.begin(), entered.end(), false);
        }
        std::vector<EdgeId> candidates =
            CandidateEdges(packing, path, path.vertices.back());
        std::shuffle(candidates.begin(), candidates.end(), rng);
        for (const EdgeId edge : candidates) {
            if (!CanSelectEdge(packing, red_counts, path, edge)) {
                continue;
            }
            bool closed = false;
            std::optional<SearchPath> next =
                ExpandPath(packing, path, edge, closed);
            if (!next) {
                continue;
            }
            if (closed) {
                return next;
            }
            if (once_per_level) {
                const VertexId reached = next->vertices[next->vertices.size() - 2];
                if (entered[reached.value]) {
                    continue;
                }
                entered[reached.value] = true;
            }
            queue.push_back(std::move(*next));
        }
    }
    return std::nullopt;
}

SearchPath FindCycle(const CyclePacking& packing,
                     VertexId start,
                     std::mt19937_64& rng) {
    if (std::optional<SearchPath> path =
            FindCycleWith(packing, start, rng, /*once_per_level=*/true)) {
        return std::move(*path);
    }
    // The per-level limit can cut every cycle through `start`; fall back to
    // the complete search.
    if (std::optional<SearchPath> path =
            FindCycleWith(packing, start, rng, /*once_per_level=*/false)) {
        return std::move(*path);
    }
    throw PackingError("no feasible alternating cycle found");
}

VertexId RandomUncovered(const CyclePacking& packing, std::mt19937_64& rng) {
    std::vector<VertexId> uncovered;
    uncovered.reserve(packing.GetGraph().VertexCount());
    for (std::size_t i = 0; i < packing.GetGraph().VertexCount(); ++i) {
        if (!packing.IsCovered(VertexId{i})) {
            uncovered.push_back(VertexId{i});
        }
    }
    if (uncovered.empty()) {
        throw PackingError("packing is already complete");
    }
    std::uniform_int_distribution<std::size_t> choose(0, uncovered.size() - 1);
    return uncovered[choose(rng)];
}

}  // namespace

RandomPackingGenerator::RandomPackingGenerator(const AdjacencyGraph& graph,
                                               std::mt19937_64& rng,
                                               GainFunction gain)
    : graph_(graph), rng_(rng), gain_(std::move(gain)) {
    if (!graph.IsValid()) {
        throw std::invalid_argument("generator requires a valid graph");
    }
    if (!gain_) {
        throw std::invalid_argument("gain function must not be empty");
    }
}

void RandomPackingGenerator::Complete(CyclePacking& partial) const {
    if (partial.graph_ != &graph_) {
        throw std::invalid_argument("partial packing belongs to another graph");
    }
    if (!partial.IsValidPartial()) {
        throw std::invalid_argument("invalid partial packing");
    }
    while (!partial.IsComplete()) {
        const VertexId start = RandomUncovered(partial, rng_);
        const SearchPath path = FindCycle(partial, start, rng_);
        for (const EdgeId edge_id : path.alt_edges) {
            const Edge& edge = graph_.GetEdge(edge_id);
            partial.selected_alt_[edge.u.value] = edge_id;
            partial.selected_alt_[edge.v.value] = edge_id;
            if (edge.kind == EdgeKind::kGray && edge.twin) {
                const Edge& twin = graph_.GetEdge(*edge.twin);
                partial.selected_alt_[twin.u.value] = twin.id;
                partial.selected_alt_[twin.v.value] = twin.id;
            }
        }
        for (const VertexId vertex : path.vertices) {
            partial.covered_[vertex.value] = true;
        }
        partial.cycles_.push_back(AlternatingCycle{path.vertices});
#ifdef GENOME_CHECK_PACKING_STEPS
        // O(graph) per cycle: on in the sanitizer build only; the finished
        // packing is always checked below.
        if (!partial.IsValidPartial()) {
            throw PackingError("cycle addition violated packing invariants");
        }
#endif
    }
    if (!partial.IsValidComplete()) {
        throw PackingError("BFS produced an invalid complete packing");
    }
}

CyclePacking RandomPackingGenerator::Run(RandomPackingOptions options) const {
    if (options.trials == 0) {
        throw std::invalid_argument("trials must be at least one");
    }
    std::optional<CyclePacking> best;
    int best_gain = std::numeric_limits<int>::min();
    for (std::size_t trial = 0; trial < options.trials; ++trial) {
        CyclePacking candidate(graph_);
        Complete(candidate);
        const int candidate_gain = gain_(candidate);
        if (!best || candidate_gain > best_gain) {
            best = std::move(candidate);
            best_gain = candidate_gain;
        }
    }
    return std::move(*best);
}

}  // namespace genome::sequeira
