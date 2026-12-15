#ifndef GENOME_SEQUEIRA_GENETIC_ALGORITHM_HPP
#define GENOME_SEQUEIRA_GENETIC_ALGORITHM_HPP

#include <cstddef>
#include <random>
#include <vector>

#include "genome/sequeira/gain.hpp"
#include "genome/sequeira/random_packings.hpp"

namespace genome::sequeira {

// Parameters of Algorithm 2 (Siqueira et al. 2024, Sect. 4).  The defaults are
// the values used in the paper's experiments (Sect. 6).
struct GeneticAlgorithmOptions {
    std::size_t total_individuals{1000};  // r
    std::size_t population_size{100};     // p
    double mutation_rate{0.2};            // m
};

struct GeneticAlgorithmResult {
    CyclePacking best;
    int best_gain{};
    // Number of individuals generated (|M| at termination).
    std::size_t generated{};
    // Maximum gain of P_0, P_1, ...; non-decreasing because of elitism.
    std::vector<int> best_gain_per_generation;
};

class GeneticAlgorithm {
public:
    // The default gain is the paper's g(H) = |H| − Σ λ(C).
    GeneticAlgorithm(const AdjacencyGraph& graph,
                     std::mt19937_64& rng,
                     GainFunction gain = IndelPotentialGain);

    [[nodiscard]] GeneticAlgorithmResult Run(
        GeneticAlgorithmOptions options = {}) const;

    // Offers the cycles of both parents in random interleaved order, keeps
    // those that leave the child a partial packing, then completes it with
    // BFS_PACK.
    [[nodiscard]] CyclePacking Crossover(const CyclePacking& first,
                                         const CyclePacking& second) const;

    // Removes each cycle with probability `rate` and completes with BFS_PACK.
    [[nodiscard]] CyclePacking Mutate(const CyclePacking& packing,
                                      double rate) const;

private:
    struct Individual {
        CyclePacking packing;
        int gain;
    };

    [[nodiscard]] const Individual& Tournament(
        const std::vector<Individual>& population) const;

    const AdjacencyGraph& graph_;
    std::mt19937_64& rng_;
    GainFunction gain_;
    RandomPackingGenerator generator_;
};

}  // namespace genome::sequeira

#endif
