#include "genome/algorithms/sbpbi.hpp"

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace genome::algorithms {

namespace {

std::vector<std::size_t> BuildExtremities(
    const std::vector<int>& natural_values) {
    std::vector<std::size_t> result(2 * (natural_values.size() + 1));
    result.front() = 0;
    result.back() = result.size() - 1;
    for (std::size_t index = 0; index < natural_values.size(); ++index) {
        const std::size_t value =
            static_cast<std::size_t>(natural_values[index]);
        result[2 * index + 1] = 2 * value - 1;
        result[2 * index + 2] = 2 * value;
    }
    return result;
}

std::optional<PrefixBlockInterchange> FindPatternA(
    const std::vector<std::size_t>& extremities, const BreakpointGraph& graph) {
    const std::size_t first = extremities[1];
    const auto first_predecessor =
        std::find(extremities.begin(), extremities.end(), first - 1);
    if (first_predecessor == extremities.end()) {
        throw std::logic_error("invalid extremity sequence");
    }
    const std::size_t j =
        static_cast<std::size_t>(first_predecessor - extremities.begin());
    for (std::size_t i = 2; i < j; ++i) {
        for (std::size_t k = j + 1; k < extremities.size(); ++k) {
            if (extremities[i] + 1 == extremities[k] &&
                graph.Vertices()[extremities[i]].cycle == 0) {
                const std::size_t middle = j + 1 == k ? i / 2 + 1 : j / 2 + 1;
                return PrefixBlockInterchange{1, i / 2 + 1, middle, k / 2 + 1};
            }
        }
    }
    return std::nullopt;
}

PrefixBlockInterchange FindPatternB(
    const std::vector<std::size_t>& extremities) {
    const std::size_t first = extremities[1];
    const auto first_predecessor =
        std::find(extremities.begin(), extremities.end(), first - 1);
    if (first_predecessor == extremities.end()) {
        throw std::logic_error("invalid extremity sequence");
    }
    const std::size_t j =
        static_cast<std::size_t>(first_predecessor - extremities.begin());
    for (std::size_t i = 2; i < j; ++i) {
        for (std::size_t k = j; k < extremities.size(); ++k) {
            if (extremities[i] == extremities[k] + 1) {
                return PrefixBlockInterchange{
                    1, i / 2 + 1, j / 2 + 1, k / 2 + 1};
            }
        }
    }
    throw std::logic_error("SBPBI pattern B was not found");
}

PrefixBlockInterchange FindPatternC(const std::vector<int>& values) {
    for (std::size_t index = 0; index + 1 < values.size(); ++index) {
        if (values[index + 1] == values[index] + 1) {
            continue;
        }
        const int target = values[index] + 1;
        const auto target_position =
            std::find(values.begin() + static_cast<std::ptrdiff_t>(index + 1),
                      values.end(),
                      target);
        if (target_position == values.end()) {
            throw std::logic_error("SBPBI target value was not found");
        }
        const std::size_t position =
            static_cast<std::size_t>(target_position - values.begin());
        return PrefixBlockInterchange{1, index + 2, index + 2, position + 1};
    }
    throw std::logic_error("SBPBI pattern C was not found");
}

}  // namespace

Permutation ApproximateSbpbi::Apply(const Permutation& permutation,
                                    const PrefixBlockInterchange& operation) {
    const std::size_t size = permutation.Size();
    const std::size_t i = operation.first_begin;
    const std::size_t j = operation.first_end;
    const std::size_t k = operation.second_begin;
    const std::size_t l = operation.second_end;
    if (!(1 <= i && i < j && j <= k && k < l && l <= size + 1)) {
        throw std::invalid_argument("invalid prefix block interchange");
    }
    std::vector<std::size_t> result(permutation.Values().begin(),
                                    permutation.Values().end());
    std::vector<std::size_t> replacement;
    replacement.reserve(l - i);
    replacement.insert(
        replacement.end(), result.begin() + (k - 1), result.begin() + (l - 1));
    replacement.insert(
        replacement.end(), result.begin() + (j - 1), result.begin() + (k - 1));
    replacement.insert(
        replacement.end(), result.begin() + (i - 1), result.begin() + (j - 1));
    std::copy(replacement.begin(), replacement.end(), result.begin() + (i - 1));
    return Permutation(std::move(result));
}

SbpbiResult ApproximateSbpbi::Sort(const Permutation& permutation) {
    Permutation current = permutation;
    std::vector<PrefixBlockInterchange> operations;
    const std::size_t maximum_operations =
        permutation.Size() * permutation.Size() + 1;
    while (!current.IsIdentity()) {
        if (operations.size() >= maximum_operations) {
            throw std::logic_error("SBPBI failed to converge");
        }
        const std::vector<int> values = current.NaturalValues();
        PrefixBlockInterchange operation{};
        if (values.front() != 1) {
            const std::vector<std::size_t> extremities =
                BuildExtremities(values);
            const BreakpointGraph graph(current);
            const std::optional<PrefixBlockInterchange> pattern =
                FindPatternA(extremities, graph);
            operation = pattern ? *pattern : FindPatternB(extremities);
        } else {
            operation = FindPatternC(values);
        }
        current = Apply(current, operation);
        operations.push_back(operation);
    }
    return SbpbiResult{std::move(current), std::move(operations)};
}

}  // namespace genome::algorithms
