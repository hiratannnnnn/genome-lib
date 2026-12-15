#include "genome/sequeira/adjacency_graph.hpp"

#include <stdexcept>

namespace genome::sequeira {

namespace {

std::size_t SideOffset(const AdjacencyGraph& graph, GenomeSide side) {
    return side == GenomeSide::kS ? 0
                                  : 2 * graph.GenomeSize(GenomeSide::kS) + 2;
}

VertexId LeftVertex(const AdjacencyGraph& graph,
                    GenomeSide side,
                    std::size_t position) {
    return VertexId{SideOffset(graph, side) + 1 + 2 * position};
}

VertexId RightVertex(const AdjacencyGraph& graph,
                     GenomeSide side,
                     std::size_t position) {
    return VertexId{SideOffset(graph, side) + 2 + 2 * position};
}

}  // namespace

AdjacencyGraph AdjacencyGraph::Build(const Genome& s, const Genome& p) {
    AdjacencyGraph graph;
    graph.s_len_ = s.Size();
    graph.p_len_ = p.Size();
    graph.vertices_.resize(2 * s.Size() + 2 * p.Size() + 4);
    graph.incidence_.resize(graph.vertices_.size());

    const auto build_vertices = [&](const Genome& genome, GenomeSide side) {
        const std::size_t base = SideOffset(graph, side);
        graph.vertices_[base] = Vertex{VertexId{base},
                                       side,
                                       VertexKind::kLeftBoundary,
                                       std::nullopt,
                                       0,
                                       0,
                                       std::nullopt,
                                       VertexId{base}};
        const std::size_t end = base + 2 * genome.Size() + 1;
        graph.vertices_[end] = Vertex{VertexId{end},
                                      side,
                                      VertexKind::kRightBoundary,
                                      std::nullopt,
                                      0,
                                      0,
                                      std::nullopt,
                                      VertexId{end}};
        for (std::size_t i = 0; i < genome.Size(); ++i) {
            const VertexId left = LeftVertex(graph, side, i);
            const VertexId right = RightVertex(graph, side, i);
            const int signed_gene = genome.SignedGene(i);
            graph.vertices_[left.value] = Vertex{left,
                                                 side,
                                                 VertexKind::kGene,
                                                 OccurrenceIndex{i},
                                                 genome.Genes()[i].label,
                                                 signed_gene > 0 ? -1 : 1,
                                                 right,
                                                 left};
            graph.vertices_[right.value] = Vertex{right,
                                                  side,
                                                  VertexKind::kGene,
                                                  OccurrenceIndex{i},
                                                  genome.Genes()[i].label,
                                                  signed_gene > 0 ? 1 : -1,
                                                  left,
                                                  right};
        }
    };
    build_vertices(s, GenomeSide::kS);
    build_vertices(p, GenomeSide::kP);

    const auto set_black = [&](VertexId a, VertexId b) {
        graph.vertices_[a.value].black_neighbor = b;
        graph.vertices_[b.value].black_neighbor = a;
    };
    const auto build_black = [&](const Genome& genome, GenomeSide side) {
        const std::size_t base = SideOffset(graph, side);
        if (genome.Size() == 0) {
            set_black(VertexId{base}, VertexId{base + 1});
            return;
        }
        set_black(VertexId{base}, LeftVertex(graph, side, 0));
        for (std::size_t i = 0; i + 1 < genome.Size(); ++i) {
            set_black(RightVertex(graph, side, i),
                      LeftVertex(graph, side, i + 1));
        }
        set_black(RightVertex(graph, side, genome.Size() - 1),
                  VertexId{base + 2 * genome.Size() + 1});
    };
    build_black(s, GenomeSide::kS);
    build_black(p, GenomeSide::kP);

    const auto add_edge = [&](VertexId u, VertexId v, EdgeKind kind) {
        const EdgeId id{graph.edges_.size()};
        graph.edges_.push_back(Edge{id,
                                    u,
                                    v,
                                    kind,
                                    std::nullopt,
                                    graph.vertices_[u.value].side,
                                    graph.vertices_[u.value].label,
                                    0});
        graph.incidence_[u.value].push_back(id);
        graph.incidence_[v.value].push_back(id);
        return id;
    };
    const auto build_red = [&](const Genome& genome,
                               const Genome& other,
                               GenomeSide side) {
        for (std::size_t i = 0; i < genome.Size(); ++i) {
            const EdgeId id = add_edge(LeftVertex(graph, side, i),
                                       RightVertex(graph, side, i),
                                       EdgeKind::kRed);
            const std::size_t here = genome.CountLabel(genome.Genes()[i].label);
            const std::size_t there = other.CountLabel(genome.Genes()[i].label);
            graph.edges_[id.value].red_limit = here > there ? here - there : 0;
        }
    };
    build_red(s, p, GenomeSide::kS);
    build_red(p, s, GenomeSide::kP);

    add_edge(VertexId{SideOffset(graph, GenomeSide::kS)},
             VertexId{SideOffset(graph, GenomeSide::kP)},
             EdgeKind::kGray);
    add_edge(VertexId{SideOffset(graph, GenomeSide::kS) + 2 * s.Size() + 1},
             VertexId{SideOffset(graph, GenomeSide::kP) + 2 * p.Size() + 1},
             EdgeKind::kGray);
    for (std::size_t i = 0; i < s.Size(); ++i) {
        for (std::size_t j = 0; j < p.Size(); ++j) {
            if (s.Genes()[i].label != p.Genes()[j].label) {
                continue;
            }
            const VertexId sl = LeftVertex(graph, GenomeSide::kS, i);
            const VertexId sr = RightVertex(graph, GenomeSide::kS, i);
            const VertexId pl = LeftVertex(graph, GenomeSide::kP, j);
            const VertexId pr = RightVertex(graph, GenomeSide::kP, j);
            const bool aligned = graph.vertices_[sl.value].extremity_sign ==
                                 graph.vertices_[pl.value].extremity_sign;
            const EdgeId first =
                add_edge(sl, aligned ? pl : pr, EdgeKind::kGray);
            const EdgeId second =
                add_edge(sr, aligned ? pr : pl, EdgeKind::kGray);
            graph.edges_[first.value].twin = second;
            graph.edges_[second.value].twin = first;
        }
    }
    if (!graph.IsValid()) {
        throw std::logic_error("constructed invalid adjacency graph");
    }
    return graph;
}

const Vertex& AdjacencyGraph::GetVertex(VertexId id) const {
    return vertices_.at(id.value);
}

const Edge& AdjacencyGraph::GetEdge(EdgeId id) const {
    return edges_.at(id.value);
}

std::span<const EdgeId> AdjacencyGraph::IncidentAltEdges(VertexId id) const {
    return incidence_.at(id.value);
}

VertexId AdjacencyGraph::Other(EdgeId edge_id, VertexId vertex_id) const {
    const Edge& candidate = GetEdge(edge_id);
    if (candidate.u == vertex_id) {
        return candidate.v;
    }
    if (candidate.v == vertex_id) {
        return candidate.u;
    }
    throw std::invalid_argument("vertex is not incident to edge");
}

std::size_t AdjacencyGraph::GenomeSize(GenomeSide side) const noexcept {
    return side == GenomeSide::kS ? s_len_ : p_len_;
}

bool AdjacencyGraph::IsValid() const noexcept {
    if (vertices_.size() != 2 * s_len_ + 2 * p_len_ + 4 ||
        incidence_.size() != vertices_.size()) {
        return false;
    }
    for (std::size_t i = 0; i < vertices_.size(); ++i) {
        const Vertex& current = vertices_[i];
        if (current.id.value != i ||
            current.black_neighbor.value >= vertices_.size() ||
            vertices_[current.black_neighbor.value].black_neighbor.value != i) {
            return false;
        }
        std::size_t red_incidence = 0;
        for (const EdgeId id : incidence_[i]) {
            if (id.value >= edges_.size()) {
                return false;
            }
            const Edge& candidate = edges_[id.value];
            if (candidate.u.value != i && candidate.v.value != i) {
                return false;
            }
            red_incidence += candidate.kind == EdgeKind::kRed;
        }
        if ((current.kind == VertexKind::kGene && red_incidence != 1) ||
            (current.kind != VertexKind::kGene && red_incidence != 0)) {
            return false;
        }
    }
    for (std::size_t i = 0; i < edges_.size(); ++i) {
        const Edge& candidate = edges_[i];
        if (candidate.id.value != i || candidate.u.value >= vertices_.size() ||
            candidate.v.value >= vertices_.size() ||
            candidate.u == candidate.v) {
            return false;
        }
        const Vertex& u = vertices_[candidate.u.value];
        const Vertex& v = vertices_[candidate.v.value];
        if (candidate.kind == EdgeKind::kRed) {
            if (!u.twin_vertex || !v.twin_vertex || *u.twin_vertex != v.id ||
                *v.twin_vertex != u.id || u.side != v.side) {
                return false;
            }
        } else if (u.side == v.side) {
            return false;
        } else if (!candidate.twin) {
            if (u.kind == VertexKind::kGene || u.kind != v.kind) {
                return false;
            }
        } else {
            if (candidate.twin->value >= edges_.size()) {
                return false;
            }
            const Edge& twin = edges_[candidate.twin->value];
            if (!twin.twin || *twin.twin != candidate.id || !u.twin_vertex ||
                !v.twin_vertex || *u.twin_vertex != twin.u ||
                *v.twin_vertex != twin.v) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace genome::sequeira
