#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "genome/algorithms/sbpbi.hpp"
#include "genome/core/genome.hpp"
#include "genome/permutation/permutation.hpp"
#include "genome/sequeira/distance.hpp"
#include "genome/sequeira/genetic_algorithm.hpp"
#include "genome/sequeira/random_packings.hpp"

namespace {

using genome::Genome;
using genome::Permutation;
using genome::algorithms::ApproximateSbpbi;
using genome::sequeira::AdjacencyGraph;
using genome::sequeira::CyclePacking;
using genome::sequeira::GenomeSide;
using genome::sequeira::OccurrenceIndex;
using genome::sequeira::RandomPackingGenerator;

std::size_t ParseSize(std::string_view text, std::string_view name) {
    std::size_t result = 0;
    const auto [end, error] =
        std::from_chars(text.data(), text.data() + text.size(), result);
    if (error != std::errc{} || end != text.data() + text.size()) {
        throw std::invalid_argument("invalid " + std::string(name));
    }
    return result;
}

std::uint64_t ParseSeed(std::string_view text) {
    std::uint64_t result = 0;
    const auto [end, error] =
        std::from_chars(text.data(), text.data() + text.size(), result);
    if (error != std::errc{} || end != text.data() + text.size()) {
        throw std::invalid_argument("invalid seed");
    }
    return result;
}

Permutation ParsePermutation(std::span<char*> arguments) {
    std::vector<int> values;
    values.reserve(arguments.size());
    for (const char* argument : arguments) {
        int value = 0;
        const std::string_view text(argument);
        const auto [end, error] =
            std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc{} || end != text.data() + text.size()) {
            throw std::invalid_argument("invalid permutation value: " +
                                        std::string(text));
        }
        values.push_back(value);
    }
    return Permutation::FromNatural(values);
}

void PrintPermutation(const Permutation& permutation) {
    const std::vector<int> values = permutation.NaturalValues();
    for (std::size_t index = 0; index < values.size(); ++index) {
        std::cout << (index == 0 ? "" : " ") << values[index];
    }
    std::cout << '\n';
}

void RunSbpbi(std::span<char*> arguments) {
    if (arguments.empty()) {
        throw std::invalid_argument("sbpbi requires permutation values");
    }
    const Permutation input = ParsePermutation(arguments);
    const auto result = ApproximateSbpbi::Sort(input);
    std::cout << "input: ";
    PrintPermutation(input);
    for (std::size_t index = 0; index < result.operations.size(); ++index) {
        const auto& operation = result.operations[index];
        std::cout << index + 1 << ": BI(" << operation.first_begin << ", "
                  << operation.first_end << ", " << operation.second_begin
                  << ", " << operation.second_end << ")\n";
    }
    std::cout << "sorted: ";
    PrintPermutation(result.sorted);
    std::cout << "operations: " << result.operations.size() << '\n';
}

void RunExhaustive(std::span<char*> arguments) {
    if (arguments.size() != 1) {
        throw std::invalid_argument("exhaustive requires n");
    }
    const std::size_t size = ParseSize(arguments[0], "size");
    Permutation permutation = Permutation::Identity(size);
    std::size_t checked = 0;
    std::size_t maximum = 0;
    Permutation worst = permutation;
    do {
        const auto result = ApproximateSbpbi::Sort(permutation);
        if (result.operations.size() > maximum) {
            maximum = result.operations.size();
            worst = permutation;
        }
        ++checked;
    } while (permutation.Advance());
    std::cout << "checked: " << checked << "\nmaximum: " << maximum
              << "\nworst: ";
    PrintPermutation(worst);
}

void RunBenchmark(std::span<char*> arguments) {
    if (arguments.size() < 2 || arguments.size() > 3) {
        throw std::invalid_argument("benchmark requires n trials [seed]");
    }
    const std::size_t size = ParseSize(arguments[0], "size");
    const std::size_t trials = ParseSize(arguments[1], "trials");
    if (trials == 0) {
        throw std::invalid_argument("trials must be positive");
    }
    const std::uint64_t seed =
        arguments.size() == 3 ? ParseSeed(arguments[2]) : 42;
    std::mt19937_64 engine(seed);
    std::vector<std::size_t> values(size);
    std::size_t total = 0;
    std::size_t maximum = 0;
    const auto begin = std::chrono::steady_clock::now();
    for (std::size_t trial = 0; trial < trials; ++trial) {
        for (std::size_t index = 0; index < size; ++index) {
            values[index] = index;
        }
        std::shuffle(values.begin(), values.end(), engine);
        const auto result = ApproximateSbpbi::Sort(Permutation(values));
        total += result.operations.size();
        maximum = std::max(maximum, result.operations.size());
    }
    const auto elapsed =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - begin);
    std::cout << "trials: " << trials << "\naverage operations: "
              << static_cast<double>(total) / static_cast<double>(trials)
              << "\nmaximum operations: " << maximum
              << "\nelapsed seconds: " << elapsed.count() << '\n';
}

void RunGenerate(std::span<char*> arguments) {
    if (arguments.empty() || arguments.size() > 2) {
        throw std::invalid_argument("generate requires n [seed]");
    }
    const std::size_t size = ParseSize(arguments[0], "size");
    const std::uint64_t seed =
        arguments.size() == 2 ? ParseSeed(arguments[1]) : 42;
    std::mt19937_64 engine(seed);
    std::vector<std::size_t> values(size);
    for (std::size_t index = 0; index < size; ++index) {
        values[index] = index;
    }
    std::shuffle(values.begin(), values.end(), engine);
    PrintPermutation(Permutation(std::move(values)));
}

void PrintAssignments(const Genome& s,
                      const Genome& p,
                      const CyclePacking& packing) {
    for (std::size_t index = 0; index < s.Size(); ++index) {
        const auto partner =
            packing.Partner(GenomeSide::kS, OccurrenceIndex{index});
        std::cout << "S[" << index << "]=" << s.SignedGene(index) << " <-> ";
        if (partner) {
            std::cout << "P[" << partner->value
                      << "]=" << p.SignedGene(partner->value);
        } else {
            std::cout << "unmatched";
        }
        std::cout << '\n';
    }
    for (std::size_t index = 0; index < p.Size(); ++index) {
        if (!packing.Partner(GenomeSide::kP, OccurrenceIndex{index})) {
            std::cout << "P[" << index << "]=" << p.SignedGene(index)
                      << " <-> unmatched\n";
        }
    }
}

void RunRandomPacking(std::span<char*> arguments) {
    if (arguments.size() < 2 || arguments.size() > 4) {
        throw std::invalid_argument(
            "random-packing requires S P [trials] [seed]");
    }
    const Genome s = Genome::Parse(arguments[0]);
    const Genome p = Genome::Parse(arguments[1]);
    const std::size_t trials =
        arguments.size() >= 3 ? ParseSize(arguments[2], "trials") : 100;
    const std::uint64_t seed =
        arguments.size() == 4 ? ParseSeed(arguments[3]) : 42;
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    std::mt19937_64 engine(seed);
    RandomPackingGenerator generator(graph, engine);
    const CyclePacking packing = generator.Run({trials});
    std::cout << "vertices: " << graph.VertexCount()
              << "\ncandidate edges: " << graph.EdgeCount()
              << "\ncycles: " << packing.Cycles().size()
              << "\nunmatched: " << packing.SelectedRedCount()
              << "\nvalid: " << (packing.IsValidComplete() ? "yes" : "no")
              << '\n';
    PrintAssignments(s, p, packing);
}

double ParseRate(const char* text) {
    std::size_t used = 0;
    const std::string value(text);
    double rate = 0.0;
    try {
        rate = std::stod(value, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used != value.size() || !(rate >= 0.0 && rate <= 1.0)) {
        throw std::invalid_argument("mutation rate must be a number in [0, 1]");
    }
    return rate;
}

void RunGeneticAlgorithm(std::span<char*> arguments) {
    if (arguments.size() < 2 || arguments.size() > 6) {
        throw std::invalid_argument(
            "genetic-algorithm requires S P [r] [p] [m] [seed]");
    }
    const Genome s = Genome::Parse(arguments[0]);
    const Genome p = Genome::Parse(arguments[1]);
    genome::sequeira::GeneticAlgorithmOptions options;
    if (arguments.size() >= 3) {
        options.total_individuals = ParseSize(arguments[2], "r");
    }
    if (arguments.size() >= 4) {
        options.population_size = ParseSize(arguments[3], "p");
    }
    if (arguments.size() >= 5) {
        options.mutation_rate = ParseRate(arguments[4]);
    }
    const std::uint64_t seed =
        arguments.size() == 6 ? ParseSeed(arguments[5]) : 42;
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    std::mt19937_64 engine(seed);
    const genome::sequeira::GeneticAlgorithmResult result =
        genome::sequeira::GeneticAlgorithm(graph, engine).Run(options);
    std::cout << "vertices: " << graph.VertexCount()
              << "\ncandidate edges: " << graph.EdgeCount()
              << "\ngenerated: " << result.generated
              << "\ncycles: " << result.best.Cycles().size()
              << "\nindel potential: "
              << genome::sequeira::TotalIndelPotential(result.best)
              << "\ngain: " << result.best_gain << "\nbest gain per generation:";
    for (const int gain : result.best_gain_per_generation) {
        std::cout << ' ' << gain;
    }
    std::cout << "\nunmatched: " << result.best.SelectedRedCount()
              << "\nvalid: " << (result.best.IsValidComplete() ? "yes" : "no")
              << '\n';
    PrintAssignments(s, p, result.best);
}

bool HasReplicas(const Genome& genome) {
    for (const auto& gene : genome.Genes()) {
        if (genome.CountLabel(gene.label) > 1) {
            return true;
        }
    }
    return false;
}

void PrintValues(const std::vector<int>& values) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        std::cout << (i == 0 ? "" : " ") << (values[i] > 0 ? "+" : "")
                  << values[i];
    }
}

void RunRid(std::span<char*> arguments) {
    namespace sq = genome::sequeira;
    if (arguments.size() < 2 || arguments.size() > 3) {
        throw std::invalid_argument("rid requires S P [seed]");
    }
    Genome s = Genome::Parse(arguments[0]);
    Genome p = Genome::Parse(arguments[1]);
    const std::uint64_t seed =
        arguments.size() == 3 ? ParseSeed(arguments[2]) : 42;
    if (HasReplicas(s) || HasReplicas(p)) {
        // Assign orthologs with the GA, then work on the relabeled strings.
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        std::mt19937_64 engine(seed);
        const sq::GeneticAlgorithmResult ga =
            sq::GeneticAlgorithm(graph, engine).Run();
        std::cout << "replicas: assigned orthologs by the genetic algorithm"
                  << " (gain " << ga.best_gain << ")\n";
        PrintAssignments(s, p, ga.best);
        sq::ReplicaFreePair pair = sq::RelabelByPacking(s, p, ga.best);
        s = std::move(pair.s);
        p = std::move(pair.p);
        std::cout << "relabeled S: " << s << "\nrelabeled P: " << p << '\n';
    }
    const sq::RidResult paper = sq::ReversalIndelDistance(s, p);
    const sq::RidResult result = sq::ImprovedReversalIndelDistance(s, p);
    std::cout << "lower bound: " << result.lower_bound
              << "\nAlgorithm 3 (paper): " << paper.operations.size()
              << "\nindels: " << result.indels
              << "\nreversals: " << result.reversals
              << "\ntotal: " << result.operations.size()
              << "\ncertified optimal: "
              << (result.certified_optimal ? "yes (total = lower bound)"
                                           : "not certified")
              << '\n';
    std::vector<int> current;
    for (std::size_t i = 0; i < s.Size(); ++i) {
        current.push_back(s.SignedGene(i));
    }
    std::cout << "  ";
    PrintValues(current);
    std::cout << '\n';
    for (const sq::Operation& operation : result.operations) {
        current = sq::ApplyOperation(current, operation);
        switch (operation.kind) {
            case sq::Operation::Kind::kReversal:
                std::cout << "rev [" << operation.first << ", "
                          << operation.last << "]: ";
                break;
            case sq::Operation::Kind::kInsertion:
                std::cout << "ins at " << operation.first << ": ";
                break;
            case sq::Operation::Kind::kDeletion:
                std::cout << "del [" << operation.first << ", "
                          << operation.last << "]: ";
                break;
        }
        PrintValues(current);
        std::cout << '\n';
    }
}

void PrintUsage() {
    std::cerr << "usage:\n"
              << "  genome sbpbi <p1> ... <pn>\n"
              << "  genome exhaustive <n>\n"
              << "  genome generate <n> [seed]\n"
              << "  genome benchmark <n> <trials> [seed]\n"
              << "  genome random-packing \"S\" \"P\" [trials] [seed]\n"
              << "  genome genetic-algorithm \"S\" \"P\" [r] [p] [m] [seed]\n"
              << "  genome rid \"S\" \"P\" [seed]\n";
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2) {
            PrintUsage();
            return 1;
        }
        const std::string_view command(argv[1]);
        const std::span<char*> arguments(argv + 2,
                                         static_cast<std::size_t>(argc - 2));
        if (command == "sbpbi") {
            RunSbpbi(arguments);
        } else if (command == "exhaustive") {
            RunExhaustive(arguments);
        } else if (command == "benchmark") {
            RunBenchmark(arguments);
        } else if (command == "generate") {
            RunGenerate(arguments);
        } else if (command == "random-packing") {
            RunRandomPacking(arguments);
        } else if (command == "genetic-algorithm") {
            RunGeneticAlgorithm(arguments);
        } else if (command == "rid") {
            RunRid(arguments);
        } else {
            PrintUsage();
            return 1;
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
