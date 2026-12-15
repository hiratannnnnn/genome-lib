#include "genome/sequeira/genetic_algorithm.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace genome::sequeira {

GeneticAlgorithm::GeneticAlgorithm(const AdjacencyGraph& graph,
                                   std::mt19937_64& rng,
                                   GainFunction gain)
    : graph_(graph), rng_(rng), gain_(gain), generator_(graph, rng, gain) {}

CyclePacking GeneticAlgorithm::Crossover(const CyclePacking& first,
                                         const CyclePacking& second) const {
    if (&first.GetGraph() != &graph_ || &second.GetGraph() != &graph_) {
        throw std::invalid_argument("parents belong to another graph");
    }
    const auto shuffled = [&](const CyclePacking& parent) {
        std::vector<std::size_t> order(parent.Cycles().size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        std::shuffle(order.begin(), order.end(), rng_);
        return order;
    };
    std::vector<std::size_t> first_order = shuffled(first);
    std::vector<std::size_t> second_order = shuffled(second);
    std::bernoulli_distribution coin(0.5);
    CyclePacking child(graph_);
    while (!child.IsComplete() &&
           (!first_order.empty() || !second_order.empty())) {
        const bool take_first =
            second_order.empty() || (!first_order.empty() && coin(rng_));
        std::vector<std::size_t>& order =
            take_first ? first_order : second_order;
        const std::size_t index = order.back();
        order.pop_back();
        (void)child.TryAddCycle(take_first ? first : second, index);
    }
    if (!child.IsComplete()) {
        generator_.Complete(child);
    }
    return child;
}

CyclePacking GeneticAlgorithm::Mutate(const CyclePacking& packing,
                                      double rate) const {
    if (&packing.GetGraph() != &graph_) {
        throw std::invalid_argument("packing belongs to another graph");
    }
    if (!(rate >= 0.0 && rate <= 1.0)) {
        throw std::invalid_argument("mutation rate must be in [0, 1]");
    }
    std::bernoulli_distribution remove(rate);
    CyclePacking child(graph_);
    for (std::size_t i = 0; i < packing.Cycles().size(); ++i) {
        if (!remove(rng_) && !child.TryAddCycle(packing, i)) {
            throw std::logic_error("sub-packing of a packing is not partial");
        }
    }
    if (!child.IsComplete()) {
        generator_.Complete(child);
    }
    return child;
}

const GeneticAlgorithm::Individual& GeneticAlgorithm::Tournament(
    const std::vector<Individual>& population) const {
    std::uniform_int_distribution<std::size_t> pick(0, population.size() - 1);
    const Individual& a = population[pick(rng_)];
    const Individual& b = population[pick(rng_)];
    return b.gain > a.gain ? b : a;
}

GeneticAlgorithmResult GeneticAlgorithm::Run(
    GeneticAlgorithmOptions options) const {
    if (options.population_size == 0) {
        throw std::invalid_argument("population size must be at least one");
    }
    if (!(options.mutation_rate >= 0.0 && options.mutation_rate <= 1.0)) {
        throw std::invalid_argument("mutation rate must be in [0, 1]");
    }
    const auto make = [&](CyclePacking packing) {
        const int gain = gain_(packing);
        return Individual{std::move(packing), gain};
    };
    const auto by_gain = [](const Individual& a, const Individual& b) {
        return a.gain < b.gain;
    };

    // P_0: p samples of BFS_PACK (Random Packings).
    std::vector<Individual> population;
    population.reserve(options.population_size);
    for (std::size_t i = 0; i < options.population_size; ++i) {
        CyclePacking packing(graph_);
        generator_.Complete(packing);
        population.push_back(make(std::move(packing)));
    }
    GeneticAlgorithmResult result{
        std::max_element(population.begin(), population.end(), by_gain)
            ->packing,
        0,
        population.size(),
        {}};
    const auto record = [&](const std::vector<Individual>& generation) {
        const Individual& best =
            *std::max_element(generation.begin(), generation.end(), by_gain);
        result.best_gain_per_generation.push_back(best.gain);
        if (result.best_gain_per_generation.size() == 1 ||
            best.gain > result.best_gain) {
            result.best = best.packing;
            result.best_gain = best.gain;
        }
    };
    record(population);

    while (result.generated < options.total_individuals) {
        // Selection and crossover.
        std::vector<Individual> next;
        next.reserve(options.population_size);
        for (std::size_t i = 0; i < options.population_size; ++i) {
            const Individual& a = Tournament(population);
            const Individual& b = Tournament(population);
            next.push_back(make(Crossover(a.packing, b.packing)));
        }
        // Mutation.
        for (Individual& individual : next) {
            individual = make(Mutate(individual.packing, options.mutation_rate));
        }
        // Elitism.
        const Individual& old_best =
            *std::max_element(population.begin(), population.end(), by_gain);
        auto worst = std::min_element(next.begin(), next.end(), by_gain);
        if (old_best.gain > worst->gain) {
            *worst = old_best;
        }
        population = std::move(next);
        result.generated += population.size();
        record(population);
    }
    return result;
}

}  // namespace genome::sequeira
