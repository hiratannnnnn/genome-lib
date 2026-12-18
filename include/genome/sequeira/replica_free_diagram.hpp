#ifndef GENOME_SEQUEIRA_REPLICA_FREE_DIAGRAM_HPP
#define GENOME_SEQUEIRA_REPLICA_FREE_DIAGRAM_HPP

#include <cstddef>
#include <span>
#include <vector>

#include "genome/sequeira/distance.hpp"

namespace genome::sequeira {

// The adjacency graph of two strings without replicas, built directly on the
// signed values in O(n): its packing is unique, so no CyclePacking is needed.
// Same conventions as AdjacencyGraph (boundaries +0 and +(M+1), red edges for
// genes of one string only) and the same results as RidLowerBound and
// AllRemRuns, which build the general graph; this class is the fast path used
// inside the search of ImprovedReversalIndelDistance.
class ReplicaFreeDiagram {
public:
    // Throws std::invalid_argument if a string has a replica or a zero.
    ReplicaFreeDiagram(std::span<const int> s, std::span<const int> p);

    [[nodiscard]] std::size_t CycleCount() const noexcept {
        return cycles_.size();
    }
    [[nodiscard]] std::size_t TotalIndelPotential() const noexcept {
        return total_lambda_;
    }
    // lb(S, P) = (|Σ_SP| + 2) − 1 − c + Σ λ(C).
    [[nodiscard]] int LowerBound() const noexcept { return lower_bound_; }

    // Whether inserting at `position` of the string on `side` cuts a
    // breakpoint, i.e. the black edge there lies in a cycle with more than
    // one black edge (not a conserved adjacency).
    [[nodiscard]] bool IsBreakpoint(GenomeSide side,
                                    std::size_t position) const;

    // All REM_RUNs allowed by the paper (as AllRemRuns), or only the first
    // one found (as FindRemRun) when `first_only`.
    [[nodiscard]] std::vector<RemRunInsertion> RemRuns(bool first_only) const;

private:
    struct Vertex {
        int genome;  // 0: S, 1: P
        int pos;     // position in the extended string (boundaries included)
        int side;    // 0: left, 1: right
    };
    [[nodiscard]] int Id(int genome, int pos, int side) const noexcept;
    [[nodiscard]] Vertex At(int id) const noexcept;
    [[nodiscard]] int Extremity(const Vertex& v) const noexcept;  // -1 tail
    [[nodiscard]] int Black(int id) const noexcept;
    [[nodiscard]] int Alternate(int id) const noexcept;
    [[nodiscard]] bool IsRed(int id) const noexcept;  // alt edge is red
    [[nodiscard]] RemRunInsertion InsertionAt(const std::vector<int>& cycle,
                                              std::size_t black,
                                              int run_genome) const;

    std::vector<int> extended_[2];
    std::vector<int> position_[2];  // label -> extended position, or -1
    int offset_{};                  // first vertex id of P
    std::vector<std::vector<int>> cycles_;  // (v[even], v[even+1]) black
    std::vector<char> breakpoint_[2];  // per black edge (left position)
    std::size_t total_lambda_{};
    int lower_bound_{};
};

}  // namespace genome::sequeira

#endif
