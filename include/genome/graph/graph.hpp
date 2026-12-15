#ifndef GENOME_GRAPH_GRAPH_HPP
#define GENOME_GRAPH_GRAPH_HPP

#include <cstddef>
#include <random>
#include <span>
#include <string>
#include <vector>

#include "genome/core/matrix.hpp"

namespace genome::graph {

struct Edge {
    std::size_t id;
    std::size_t from;
    std::size_t to;
    double weight;

    friend bool operator==(const Edge&, const Edge&) = default;
};

class Graph {
public:
    explicit Graph(std::size_t vertex_count = 0, bool directed = false);

    void AddEdge(std::size_t from, std::size_t to, double weight = 1.0);

    [[nodiscard]] std::size_t VertexCount() const noexcept;
    [[nodiscard]] std::size_t EdgeCount() const noexcept;
    [[nodiscard]] bool Directed() const noexcept;
    [[nodiscard]] std::span<const Edge> Edges() const noexcept;
    [[nodiscard]] std::span<const std::size_t> IncidentEdges(
        std::size_t vertex) const;
    [[nodiscard]] std::vector<std::size_t> Neighbors(std::size_t vertex) const;
    [[nodiscard]] std::vector<std::size_t> Degrees() const;
    [[nodiscard]] std::vector<std::size_t> OddVertices() const;
    [[nodiscard]] bool IsTree() const;
    [[nodiscard]] IntMatrix ToAdjacencyMatrix() const;
    [[nodiscard]] DoubleMatrix ToCostMatrix(double no_edge = 0.0) const;

    static Graph FromAdjacencyMatrix(const IntMatrix& matrix,
                                     bool directed = false);
    static Graph FromCostMatrix(const DoubleMatrix& matrix,
                                bool directed = false,
                                double no_edge = 0.0);

private:
    void CheckVertex(std::size_t vertex) const;

    bool directed_;
    std::vector<Edge> edges_;
    std::vector<std::vector<std::size_t>> incidence_;
};

struct NamedGraph {
    Graph graph;
    std::vector<std::string> vertex_names;
};

[[nodiscard]] Graph Complement(const Graph& graph);
[[nodiscard]] NamedGraph LineGraph(const Graph& graph);
[[nodiscard]] bool NeedsDoubleEdge(const Graph& graph);

[[nodiscard]] Graph GenerateRandomUndirected(std::size_t vertex_count,
                                             double edge_probability,
                                             std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomConnected(std::size_t vertex_count,
                                            double edge_probability,
                                            std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomDirected(std::size_t vertex_count,
                                           double edge_probability,
                                           std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomDag(std::size_t vertex_count,
                                      double edge_probability,
                                      std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomBipartite(std::size_t left_size,
                                            std::size_t right_size,
                                            double edge_probability,
                                            std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomWeightedUndirected(std::size_t vertex_count,
                                                     double minimum_weight,
                                                     double maximum_weight,
                                                     double edge_probability,
                                                     std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomWeightedDirected(std::size_t vertex_count,
                                                   double minimum_weight,
                                                   double maximum_weight,
                                                   double edge_probability,
                                                   std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomWeightedBipartite(std::size_t left_size,
                                                    std::size_t right_size,
                                                    double minimum_weight,
                                                    double maximum_weight,
                                                    double edge_probability,
                                                    std::mt19937_64& engine);
[[nodiscard]] Graph GenerateRandomTree(std::size_t vertex_count,
                                       std::mt19937_64& engine);

}  // namespace genome::graph

#endif  // GENOME_GRAPH_GRAPH_HPP
