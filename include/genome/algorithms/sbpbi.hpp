#ifndef GENOME_ALGORITHMS_SBPBI_HPP
#define GENOME_ALGORITHMS_SBPBI_HPP

#include <cstddef>
#include <vector>

#include "genome/permutation/permutation.hpp"

namespace genome::algorithms {

struct PrefixBlockInterchange {
    std::size_t first_begin;
    std::size_t first_end;
    std::size_t second_begin;
    std::size_t second_end;

    friend bool operator==(const PrefixBlockInterchange&,
                           const PrefixBlockInterchange&) = default;
};

struct SbpbiResult {
    Permutation sorted;
    std::vector<PrefixBlockInterchange> operations;
};

class ApproximateSbpbi {
public:
    [[nodiscard]] static SbpbiResult Sort(const Permutation& permutation);
    [[nodiscard]] static Permutation Apply(
        const Permutation& permutation,
        const PrefixBlockInterchange& operation);
};

}  // namespace genome::algorithms

#endif  // GENOME_ALGORITHMS_SBPBI_HPP
