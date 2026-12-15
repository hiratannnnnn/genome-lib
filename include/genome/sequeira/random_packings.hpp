#ifndef GENOME_SEQUEIRA_RANDOM_PACKINGS_HPP
#define GENOME_SEQUEIRA_RANDOM_PACKINGS_HPP

#include <cstddef>
#include <functional>
#include <random>
#include <stdexcept>

#include "genome/sequeira/cycle_packing.hpp"

namespace genome::sequeira {

class PackingError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

using GainFunction = std::function<int(const CyclePacking&)>;

struct RandomPackingOptions {
    std::size_t trials{100};
};

class RandomPackingGenerator {
public:
    RandomPackingGenerator(const AdjacencyGraph& graph,
                           std::mt19937_64& rng,
                           GainFunction gain = CycleCountGain);

    [[nodiscard]] CyclePacking Run(RandomPackingOptions options = {}) const;
    void Complete(CyclePacking& partial) const;

private:
    const AdjacencyGraph& graph_;
    std::mt19937_64& rng_;
    GainFunction gain_;
};

}  // namespace genome::sequeira

#endif
