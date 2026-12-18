#ifndef GENOME_ALGORITHMS_REVERSAL_HPP
#define GENOME_ALGORITHMS_REVERSAL_HPP

#include <cstddef>
#include <span>
#include <vector>

namespace genome::algorithms {

// Signed reversal of the positions [first, last] (inclusive): the block is
// reversed and every sign in it is flipped.
struct Reversal {
    std::size_t first;
    std::size_t last;

    friend bool operator==(const Reversal&, const Reversal&) = default;
};

// Ingredients of the Hannenhalli–Pevzner formula d = n + 1 − c + h + f for
// sorting a signed permutation of {1..n} into the identity by reversals.
struct ReversalAnalysis {
    std::size_t size{};      // n
    std::size_t cycles{};    // c: cycles of the extended breakpoint graph
    std::size_t hurdles{};   // h
    bool fortress{};         // f
    std::size_t distance{};  // d
};

// Throws std::invalid_argument unless `signed_permutation` contains each of
// ±1, ..., ±n exactly once (up to sign).
[[nodiscard]] ReversalAnalysis AnalyzeReversals(
    std::span<const int> signed_permutation);

[[nodiscard]] std::size_t ReversalDistance(
    std::span<const int> signed_permutation);

[[nodiscard]] std::vector<int> ApplyReversal(std::span<const int> values,
                                             Reversal reversal);

// An optimal sorting sequence (length = ReversalDistance).  Each step takes a
// reversal that decreases the exact distance: first among the O(n) reversals
// suggested by oriented gray edges (O(n^3) per step), and only if none works
// (hurdles) among all O(n^2) reversals.
[[nodiscard]] std::vector<Reversal> SortByReversals(
    std::span<const int> signed_permutation);

}  // namespace genome::algorithms

#endif  // GENOME_ALGORITHMS_REVERSAL_HPP
