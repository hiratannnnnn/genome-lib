#include <algorithm>
#include <array>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "genome/algorithms/sbpbi.hpp"
#include "genome/core/matrix.hpp"
#include "genome/graph/graph.hpp"
#include "genome/io/io.hpp"
#include "genome/permutation/permutation.hpp"

namespace {

int failures = 0;

void Check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

template <typename Exception, typename Function>
void CheckThrows(Function&& function, const std::string& message) {
    try {
        function();
        Check(false, message);
    } catch (const Exception&) {
        Check(true, message);
    } catch (...) {
        Check(false, message + " (wrong exception)");
    }
}

void TestMatrix() {
    genome::IntMatrix values(2, 2);
    values(0, 0) = 1;
    values(0, 1) = 2;
    values(1, 0) = 3;
    values(1, 1) = 4;
    Check(genome::Multiply(values, genome::IntMatrix::Identity(2)) == values,
          "matrix multiplication");
    Check(genome::Sum(values) == 10, "matrix sum");
    values.SwapVertices(0, 1);
    Check(values(0, 0) == 4 && values(0, 1) == 3 && values(1, 0) == 2 &&
              values(1, 1) == 1,
          "swap matrix vertices");
    CheckThrows<std::invalid_argument>(
        [&] {
            (void)genome::Multiply(genome::IntMatrix(2, 3),
                                   genome::IntMatrix(2, 2));
        },
        "reject incompatible dimensions");
}

void TestGraph() {
    genome::graph::Graph path(4);
    path.AddEdge(0, 1);
    path.AddEdge(1, 2);
    path.AddEdge(2, 3);
    Check(path.IsTree(), "path is a tree");
    Check(path.Degrees() == std::vector<std::size_t>({1, 2, 2, 1}),
          "graph degrees");
    Check(path.OddVertices() == std::vector<std::size_t>({0, 3}),
          "odd graph vertices");
    const genome::IntMatrix adjacency = path.ToAdjacencyMatrix();
    Check(genome::graph::Graph::FromAdjacencyMatrix(adjacency).EdgeCount() == 3,
          "adjacency matrix roundtrip");
    Check(genome::graph::Complement(path).EdgeCount() == 3, "graph complement");
    const genome::graph::NamedGraph line = genome::graph::LineGraph(path);
    Check(line.graph.VertexCount() == 3 && line.graph.EdgeCount() == 2,
          "line graph");

    std::mt19937_64 engine(42);
    for (std::size_t size = 0; size <= 20; ++size) {
        const genome::graph::Graph tree =
            genome::graph::GenerateRandomTree(size, engine);
        Check(size == 0 ? !tree.IsTree() : tree.IsTree(),
              "generated tree #" + std::to_string(size));
    }
    Check(
        genome::graph::GenerateRandomBipartite(3, 5, 1.0, engine).EdgeCount() ==
            15,
        "unequal complete bipartite graph");
    Check(genome::graph::GenerateRandomDag(8, 1.0, engine).EdgeCount() == 28,
          "complete ordered DAG");
    const genome::graph::Graph weighted =
        genome::graph::GenerateRandomWeightedUndirected(
            5, 2.0, 3.0, 1.0, engine);
    Check(weighted.EdgeCount() == 10 &&
              std::all_of(weighted.Edges().begin(),
                          weighted.Edges().end(),
                          [](const genome::graph::Edge& edge) {
                              return edge.weight >= 2.0 && edge.weight <= 3.0;
                          }),
          "weighted graph generator");
    genome::graph::Graph complete(4);
    for (std::size_t from = 0; from < 4; ++from) {
        for (std::size_t to = from + 1; to < 4; ++to) {
            complete.AddEdge(from, to);
        }
    }
    Check(genome::graph::NeedsDoubleEdge(complete),
          "complete even graph needs a double edge");
}

void TestPermutation() {
    const std::array values{3, 1, 4, 2};
    const genome::Permutation permutation =
        genome::Permutation::FromNatural(values);
    Check(permutation.NaturalValues() == std::vector<int>({3, 1, 4, 2}),
          "natural permutation conversion");
    Check(permutation.Inverse().Compose(permutation).IsIdentity(),
          "inverse and composition");
    Check(genome::Permutation::Identity(5).CountBreakpoints() == 0,
          "identity breakpoints");
    Check(permutation.Find(3) == 2, "find permutation value");
    Check(genome::BreakpointGraph(genome::Permutation::Identity(4))
                  .CycleCount() == 5,
          "identity breakpoint cycles");
    CheckThrows<std::invalid_argument>(
        [] {
            (void)genome::Permutation(std::vector<std::size_t>{0, 0});
        },
        "reject duplicate permutation values");
}

void TestSbpbi() {
    for (std::size_t size = 0; size <= 7; ++size) {
        genome::Permutation permutation = genome::Permutation::Identity(size);
        do {
            const auto result =
                genome::algorithms::ApproximateSbpbi::Sort(permutation);
            Check(result.sorted.IsIdentity(),
                  "SBPBI sorts n=" + std::to_string(size));
            genome::Permutation replay = permutation;
            for (const auto& operation : result.operations) {
                replay = genome::algorithms::ApproximateSbpbi::Apply(replay,
                                                                     operation);
            }
            Check(replay == result.sorted,
                  "SBPBI replay n=" + std::to_string(size));
        } while (permutation.Advance());
    }
}

void TestIo() {
    const std::filesystem::path path = std::filesystem::temp_directory_path() /
                                       "genome_lib_cpp_matrix_test.txt";
    genome::IntMatrix matrix(3, 3);
    matrix(0, 1) = 1;
    matrix(1, 0) = 1;
    genome::io::WriteAdjacencyMatrix(matrix, path);
    Check(genome::io::ReadAdjacencyMatrix(path) == matrix,
          "matrix file roundtrip");
    std::filesystem::remove(path);
}

}  // namespace

int main() {
    TestMatrix();
    TestGraph();
    TestPermutation();
    TestSbpbi();
    TestIo();
    if (failures == 0) {
        std::cout << "All core C++ tests passed\n";
    }
    return failures != 0;
}
