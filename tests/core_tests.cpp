#include <algorithm>
#include <array>
#include <deque>
#include <filesystem>
#include <map>
#include <numeric>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "genome/algorithms/reversal.hpp"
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

// Exact reversal distances to the identity of all signed permutations of size
// n, by breadth-first search from the identity (reversals are involutions).
std::map<std::vector<int>, std::size_t> BruteForceReversalDistances(int n) {
    std::vector<int> identity(static_cast<std::size_t>(n));
    std::iota(identity.begin(), identity.end(), 1);
    std::map<std::vector<int>, std::size_t> distance{{identity, 0}};
    std::deque<std::vector<int>> queue{identity};
    while (!queue.empty()) {
        const std::vector<int> current = queue.front();
        queue.pop_front();
        const std::size_t d = distance[current];
        for (std::size_t first = 0; first < current.size(); ++first) {
            for (std::size_t last = first; last < current.size(); ++last) {
                std::vector<int> next =
                    genome::algorithms::ApplyReversal(current, {first, last});
                if (distance.emplace(next, d + 1).second) {
                    queue.push_back(std::move(next));
                }
            }
        }
    }
    return distance;
}

void TestReversalDistance() {
    using genome::algorithms::AnalyzeReversals;
    using genome::algorithms::ReversalDistance;
    using genome::algorithms::SortByReversals;
    Check(ReversalDistance(std::vector<int>{}) == 0, "empty permutation");
    Check(ReversalDistance(std::vector<int>{-1}) == 1, "single negative");
    // +3 +2 +1 is the smallest permutation with a hurdle.
    const auto hurdle = AnalyzeReversals(std::vector<int>{3, 2, 1});
    Check(hurdle.hurdles == 1 && hurdle.distance == 3, "hurdle example");
    for (const std::vector<int>& bad : {std::vector<int>{1, 1},
                                        std::vector<int>{0},
                                        std::vector<int>{1, 3}}) {
        CheckThrows<std::invalid_argument>(
            [&] { (void)ReversalDistance(bad); }, "reject non-permutation");
    }

    std::size_t with_hurdles = 0;
    for (int n = 1; n <= 6; ++n) {
        for (const auto& [permutation, expected] :
             BruteForceReversalDistances(n)) {
            const auto analysis = AnalyzeReversals(permutation);
            with_hurdles += analysis.hurdles > 0;
            if (analysis.distance != expected) {
                Check(false, "Hannenhalli-Pevzner formula, n=" +
                                 std::to_string(n));
                break;
            }
        }
    }
    Check(with_hurdles > 0, "brute force covers permutations with hurdles");

    std::mt19937_64 rng(42);
    for (int test = 0; test < 20; ++test) {
        std::vector<int> values(12);
        std::iota(values.begin(), values.end(), 1);
        std::shuffle(values.begin(), values.end(), rng);
        for (int& value : values) {
            if ((rng() & 1U) != 0) {
                value = -value;
            }
        }
        const auto sequence = SortByReversals(values);
        std::vector<int> current = values;
        for (const auto& reversal : sequence) {
            current = genome::algorithms::ApplyReversal(current, reversal);
        }
        Check(std::is_sorted(current.begin(), current.end()) &&
                  current.front() == 1 &&
                  sequence.size() == ReversalDistance(values),
              "optimal sorting sequence");
    }
}

}  // namespace

int main() {
    TestReversalDistance();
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
