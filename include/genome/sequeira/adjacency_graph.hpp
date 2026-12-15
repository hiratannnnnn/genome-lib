#ifndef GENOME_SEQUEIRA_ADJACENCY_GRAPH_HPP
#define GENOME_SEQUEIRA_ADJACENCY_GRAPH_HPP

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "genome/core/genome.hpp"

namespace genome::sequeira {

struct VertexId {
    std::size_t value;
    friend bool operator==(VertexId, VertexId) = default;
};

struct EdgeId {
    std::size_t value;
    friend bool operator==(EdgeId, EdgeId) = default;
};

struct OccurrenceIndex {
    std::size_t value;
    friend bool operator==(OccurrenceIndex, OccurrenceIndex) = default;
};

enum class GenomeSide { kS, kP };
enum class VertexKind { kGene, kLeftBoundary, kRightBoundary };
enum class EdgeKind { kRed, kGray };

struct Vertex {
    VertexId id;
    GenomeSide side;
    VertexKind kind;
    std::optional<OccurrenceIndex> occurrence;
    int label{};
    int extremity_sign{};
    std::optional<VertexId> twin_vertex;
    VertexId black_neighbor;
};

struct Edge {
    EdgeId id;
    VertexId u;
    VertexId v;
    EdgeKind kind;
    std::optional<EdgeId> twin;
    GenomeSide side;
    int label{};
    std::size_t red_limit{};
};

class AdjacencyGraph {
public:
    static AdjacencyGraph Build(const Genome& s, const Genome& p);

    [[nodiscard]] const Vertex& GetVertex(VertexId id) const;
    [[nodiscard]] const Edge& GetEdge(EdgeId id) const;
    [[nodiscard]] std::span<const EdgeId> IncidentAltEdges(VertexId id) const;
    [[nodiscard]] VertexId Other(EdgeId edge, VertexId vertex) const;
    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] std::size_t VertexCount() const noexcept {
        return vertices_.size();
    }
    [[nodiscard]] std::size_t EdgeCount() const noexcept {
        return edges_.size();
    }
    [[nodiscard]] std::size_t GenomeSize(GenomeSide side) const noexcept;

private:
    std::vector<Vertex> vertices_;
    std::vector<Edge> edges_;
    std::vector<std::vector<EdgeId>> incidence_;
    std::size_t s_len_{};
    std::size_t p_len_{};
};

}  // namespace genome::sequeira

#endif
