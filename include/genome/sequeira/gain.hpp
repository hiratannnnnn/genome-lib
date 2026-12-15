#ifndef GENOME_SEQUEIRA_GAIN_HPP
#define GENOME_SEQUEIRA_GAIN_HPP

#include <cstddef>

#include "genome/sequeira/cycle_packing.hpp"

namespace genome::sequeira {

// Number of runs Λ(C) of a cycle (Siqueira et al. 2024, Sect. 5).  A run is a
// maximal stretch of the cycle whose red edges all belong to one genome; gray
// and black edges do not break a run.  The result is 0, 1, or even.
[[nodiscard]] std::size_t CycleRunCount(const CyclePacking& packing,
                                        const AlternatingCycle& cycle);

// Indel potential λ(C) = ⌈(Λ+1)/2⌉ for Λ > 0, and 0 otherwise.
[[nodiscard]] constexpr std::size_t IndelPotential(std::size_t runs) noexcept {
    return runs == 0 ? 0 : (runs + 2) / 2;
}

// Σ_{C ∈ H} λ(C).
[[nodiscard]] std::size_t TotalIndelPotential(const CyclePacking& packing);

// The gain g(H) = |H| − Σ λ(C) used by the paper for RID/RTID.
[[nodiscard]] int IndelPotentialGain(const CyclePacking& packing);

}  // namespace genome::sequeira

#endif
