#include "genome/graph/graph.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace genome::graph {

namespace {

void ValidateProbability(double probability) {
    if (!std::isfinite(probability) || probability < 0.0 || probability > 1.0) {
        throw std::invalid_argument("edge probability must be in [0, 1]");
    }
}

void ValidateWeightRange(double minimum, double maximum) {
    if (!std::isfinite(minimum) || !std::isfinite(maximum) ||
        minimum > maximum) {
        throw std::invalid_argument("invalid edge weight range");
    }
}

std::string EdgeName(const Edge& edge, bool directed) {
    return std::to_string(edge.from) + (directed ? "->" : "--") +
           std::to_string(edge.to);
}

}  // namespace

Graph::Graph(std::size_t vertex_count, bool directed)
    : directed_(directed), incidence_(vertex_count) {}

void Graph::AddEdge(std::size_t from, std::size_t to, double weight) {
    CheckVertex(from);
    CheckVertex(to);
    if (from == to) {
        throw std::invalid_argument("self-loops are not supported");
    }
    if (!std::isfinite(weight)) {
        throw std::invalid_argument("edge weight must be finite");
    }
    const std::size_t id = edges_.size();
    edges_.push_back(Edge{id, from, to, weight});
    incidence_[from].push_back(id);
    if (!directed_) {
        incidence_[to].push_back(id);
    }
}

std::size_t Graph::VertexCount() const noexcept {
    return incidence_.size();
}

std::size_t Graph::EdgeCount() const noexcept {
    return edges_.size();
}

bool Graph::Directed() const noexcept {
    return directed_;
}

std::span<const Edge> Graph::Edges() const noexcept {
    return edges_;
}

std::span<const std::size_t> Graph::IncidentEdges(std::size_t vertex) const {
    CheckVertex(vertex);
    return incidence_[vertex];
}

std::vector<std::size_t> Graph::Neighbors(std::size_t vertex) const {
    CheckVertex(vertex);
    std::vector<std::size_t> result;
    result.reserve(incidence_[vertex].size());
    for (const std::size_t edge_id : incidence_[vertex]) {
        const Edge& edge = edges_[edge_id];
        result.push_back(edge.from == vertex ? edge.to : edge.from);
    }
    return result;
}

std::vector<std::size_t> Graph::Degrees() const {
    std::vector<std::size_t> result(VertexCount());
    for (std::size_t vertex = 0; vertex < VertexCount(); ++vertex) {
        result[vertex] = incidence_[vertex].size();
    }
    return result;
}

std::vector<std::size_t> Graph::OddVertices() const {
    const std::vector<std::size_t> degrees = Degrees();
    std::vector<std::size_t> result;
    for (std::size_t vertex = 0; vertex < degrees.size(); ++vertex) {
        if (degrees[vertex] % 2 != 0) {
            result.push_back(vertex);
        }
    }
    return result;
}

bool Graph::IsTree() const {
    if (directed_ || VertexCount() == 0 || EdgeCount() + 1 != VertexCount()) {
        return false;
    }
    std::vector<bool> visited(VertexCount(), false);
    std::vector<std::size_t> pending{0};
    visited[0] = true;
    while (!pending.empty()) {
        const std::size_t vertex = pending.back();
        pending.pop_back();
        for (const std::size_t neighbor : Neighbors(vertex)) {
            if (!visited[neighbor]) {
                visited[neighbor] = true;
                pending.push_back(neighbor);
            }
        }
    }
    return std::all_of(
        visited.begin(), visited.end(), [](bool value) { return value; });
}

IntMatrix Graph::ToAdjacencyMatrix() const {
    IntMatrix result(VertexCount(), VertexCount());
    for (const Edge& edge : edges_) {
        result(edge.from, edge.to) = 1;
        if (!directed_) {
            result(edge.to, edge.from) = 1;
        }
    }
    return result;
}

DoubleMatrix Graph::ToCostMatrix(double no_edge) const {
    DoubleMatrix result(VertexCount(), VertexCount(), no_edge);
    for (const Edge& edge : edges_) {
        result(edge.from, edge.to) = edge.weight;
        if (!directed_) {
            result(edge.to, edge.from) = edge.weight;
        }
    }
    return result;
}

Graph Graph::FromAdjacencyMatrix(const IntMatrix& matrix, bool directed) {
    if (matrix.Rows() != matrix.Columns()) {
        throw std::invalid_argument("adjacency matrix must be square");
    }
    if (!directed && !IsSymmetric(matrix)) {
        throw std::invalid_argument(
            "undirected adjacency matrix is asymmetric");
    }
    Graph result(matrix.Rows(), directed);
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        const std::size_t first_column = directed ? 0 : row + 1;
        for (std::size_t column = first_column; column < matrix.Columns();
             ++column) {
            if (row != column && matrix(row, column) != 0) {
                result.AddEdge(
                    row, column, static_cast<double>(matrix(row, column)));
            }
        }
    }
    return result;
}

Graph Graph::FromCostMatrix(const DoubleMatrix& matrix,
                            bool directed,
                            double no_edge) {
    if (matrix.Rows() != matrix.Columns()) {
        throw std::invalid_argument("cost matrix must be square");
    }
    if (!directed && !IsSymmetric(matrix)) {
        throw std::invalid_argument("undirected cost matrix is asymmetric");
    }
    Graph result(matrix.Rows(), directed);
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        const std::size_t first_column = directed ? 0 : row + 1;
        for (std::size_t column = first_column; column < matrix.Columns();
             ++column) {
            const double weight = matrix(row, column);
            if (row != column && weight != no_edge) {
                result.AddEdge(row, column, weight);
            }
        }
    }
    return result;
}

void Graph::CheckVertex(std::size_t vertex) const {
    if (vertex >= VertexCount()) {
        throw std::out_of_range("graph vertex out of range");
    }
}

Graph Complement(const Graph& graph) {
    const IntMatrix adjacency = graph.ToAdjacencyMatrix();
    Graph result(graph.VertexCount(), graph.Directed());
    for (std::size_t from = 0; from < graph.VertexCount(); ++from) {
        const std::size_t first_to = graph.Directed() ? 0 : from + 1;
        for (std::size_t to = first_to; to < graph.VertexCount(); ++to) {
            if (from != to && adjacency(from, to) == 0) {
                result.AddEdge(from, to);
            }
        }
    }
    return result;
}

NamedGraph LineGraph(const Graph& graph) {
    Graph result(graph.EdgeCount(), graph.Directed());
    std::vector<std::string> names;
    names.reserve(graph.EdgeCount());
    for (const Edge& edge : graph.Edges()) {
        names.push_back(EdgeName(edge, graph.Directed()));
    }
    for (std::size_t first = 0; first < graph.EdgeCount(); ++first) {
        const std::size_t second_begin = graph.Directed() ? 0 : first + 1;
        for (std::size_t second = second_begin; second < graph.EdgeCount();
             ++second) {
            if (first == second) {
                continue;
            }
            const Edge& left = graph.Edges()[first];
            const Edge& right = graph.Edges()[second];
            const bool adjacent =
                graph.Directed()
                    ? left.to == right.from
                    : left.from == right.from || left.from == right.to ||
                          left.to == right.from || left.to == right.to;
            if (adjacent) {
                result.AddEdge(first, second);
            }
        }
    }
    return NamedGraph{std::move(result), std::move(names)};
}

bool NeedsDoubleEdge(const Graph& graph) {
    if (graph.Directed() || graph.VertexCount() % 2 != 0) {
        return false;
    }
    const std::vector<std::size_t> degrees = graph.Degrees();
    return std::any_of(degrees.begin(), degrees.end(), [&](std::size_t degree) {
        return degree + 1 == graph.VertexCount();
    });
}

Graph GenerateRandomUndirected(std::size_t vertex_count,
                               double edge_probability,
                               std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    std::bernoulli_distribution select(edge_probability);
    Graph result(vertex_count, false);
    for (std::size_t from = 0; from < vertex_count; ++from) {
        for (std::size_t to = from + 1; to < vertex_count; ++to) {
            if (select(engine)) {
                result.AddEdge(from, to);
            }
        }
    }
    return result;
}

Graph GenerateRandomConnected(std::size_t vertex_count,
                              double edge_probability,
                              std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    Graph result(vertex_count, false);
    if (vertex_count == 0) {
        return result;
    }
    std::vector<std::size_t> order(vertex_count);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), engine);
    for (std::size_t index = 1; index < order.size(); ++index) {
        result.AddEdge(order[index - 1], order[index]);
    }
    const IntMatrix initial = result.ToAdjacencyMatrix();
    std::bernoulli_distribution select(edge_probability);
    for (std::size_t from = 0; from < vertex_count; ++from) {
        for (std::size_t to = from + 1; to < vertex_count; ++to) {
            if (initial(from, to) == 0 && select(engine)) {
                result.AddEdge(from, to);
            }
        }
    }
    return result;
}

Graph GenerateRandomDirected(std::size_t vertex_count,
                             double edge_probability,
                             std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    std::bernoulli_distribution select(edge_probability);
    Graph result(vertex_count, true);
    for (std::size_t from = 0; from < vertex_count; ++from) {
        for (std::size_t to = 0; to < vertex_count; ++to) {
            if (from != to && select(engine)) {
                result.AddEdge(from, to);
            }
        }
    }
    return result;
}

Graph GenerateRandomDag(std::size_t vertex_count,
                        double edge_probability,
                        std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    std::bernoulli_distribution select(edge_probability);
    Graph result(vertex_count, true);
    for (std::size_t from = 0; from < vertex_count; ++from) {
        for (std::size_t to = from + 1; to < vertex_count; ++to) {
            if (select(engine)) {
                result.AddEdge(from, to);
            }
        }
    }
    return result;
}

Graph GenerateRandomBipartite(std::size_t left_size,
                              std::size_t right_size,
                              double edge_probability,
                              std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    std::bernoulli_distribution select(edge_probability);
    Graph result(left_size + right_size, false);
    for (std::size_t left = 0; left < left_size; ++left) {
        for (std::size_t right = 0; right < right_size; ++right) {
            if (select(engine)) {
                result.AddEdge(left, left_size + right);
            }
        }
    }
    return result;
}

Graph GenerateRandomWeightedUndirected(std::size_t vertex_count,
                                       double minimum_weight,
                                       double maximum_weight,
                                       double edge_probability,
                                       std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    ValidateWeightRange(minimum_weight, maximum_weight);
    std::bernoulli_distribution select(edge_probability);
    std::uniform_real_distribution<double> weight(minimum_weight,
                                                  maximum_weight);
    Graph result(vertex_count, false);
    for (std::size_t from = 0; from < vertex_count; ++from) {
        for (std::size_t to = from + 1; to < vertex_count; ++to) {
            if (select(engine)) {
                result.AddEdge(from, to, weight(engine));
            }
        }
    }
    return result;
}

Graph GenerateRandomWeightedDirected(std::size_t vertex_count,
                                     double minimum_weight,
                                     double maximum_weight,
                                     double edge_probability,
                                     std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    ValidateWeightRange(minimum_weight, maximum_weight);
    std::bernoulli_distribution select(edge_probability);
    std::uniform_real_distribution<double> weight(minimum_weight,
                                                  maximum_weight);
    Graph result(vertex_count, true);
    for (std::size_t from = 0; from < vertex_count; ++from) {
        for (std::size_t to = 0; to < vertex_count; ++to) {
            if (from != to && select(engine)) {
                result.AddEdge(from, to, weight(engine));
            }
        }
    }
    return result;
}

Graph GenerateRandomWeightedBipartite(std::size_t left_size,
                                      std::size_t right_size,
                                      double minimum_weight,
                                      double maximum_weight,
                                      double edge_probability,
                                      std::mt19937_64& engine) {
    ValidateProbability(edge_probability);
    ValidateWeightRange(minimum_weight, maximum_weight);
    std::bernoulli_distribution select(edge_probability);
    std::uniform_real_distribution<double> weight(minimum_weight,
                                                  maximum_weight);
    Graph result(left_size + right_size, false);
    for (std::size_t left = 0; left < left_size; ++left) {
        for (std::size_t right = 0; right < right_size; ++right) {
            if (select(engine)) {
                result.AddEdge(left, left_size + right, weight(engine));
            }
        }
    }
    return result;
}

Graph GenerateRandomTree(std::size_t vertex_count, std::mt19937_64& engine) {
    Graph result(vertex_count, false);
    if (vertex_count <= 1) {
        return result;
    }
    if (vertex_count == 2) {
        result.AddEdge(0, 1);
        return result;
    }
    std::uniform_int_distribution<std::size_t> choose(0, vertex_count - 1);
    std::vector<std::size_t> prufer(vertex_count - 2);
    std::vector<std::size_t> degree(vertex_count, 1);
    for (std::size_t& value : prufer) {
        value = choose(engine);
        ++degree[value];
    }
    for (const std::size_t value : prufer) {
        const auto leaf = std::find(degree.begin(), degree.end(), 1);
        const std::size_t leaf_index =
            static_cast<std::size_t>(leaf - degree.begin());
        result.AddEdge(leaf_index, value);
        --degree[leaf_index];
        --degree[value];
    }
    const auto first = std::find(degree.begin(), degree.end(), 1);
    const auto second = std::find(first + 1, degree.end(), 1);
    result.AddEdge(static_cast<std::size_t>(first - degree.begin()),
                   static_cast<std::size_t>(second - degree.begin()));
    return result;
}

}  // namespace genome::graph
