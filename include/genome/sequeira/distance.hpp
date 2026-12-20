#ifndef GENOME_SEQUEIRA_DISTANCE_HPP
#define GENOME_SEQUEIRA_DISTANCE_HPP

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

#include "genome/core/genome.hpp"
#include "genome/sequeira/cycle_packing.hpp"

namespace genome::sequeira {

// A rearrangement or indel on a string of signed genes.
struct Operation {
    enum class Kind { kReversal, kInsertion, kDeletion };
    Kind kind;
    // kReversal / kDeletion: positions [first, last] (inclusive).
    // kInsertion: `genes` is inserted before position `first`.
    std::size_t first{};
    std::size_t last{};
    std::vector<int> genes;
};

[[nodiscard]] std::vector<int> ApplyOperation(std::span<const int> values,
                                              const Operation& operation);
[[nodiscard]] std::vector<int> ApplyOperations(
    std::span<const int> values, std::span<const Operation> operations);

// One application of REM_RUN (Siqueira et al. 2024, Sect. 5): insert `genes`
// before position `position` of the genome on `side`.
struct RemRunInsertion {
    GenomeSide side;
    std::size_t position;
    std::vector<int> genes;
};

// The lower bound lb(S, P) = |Σ_SP| − 1 − |H| + Σ λ(C) of Willing et al.
// (2021) for strings without replicas; Σ_SP counts the common genes and the
// two boundary symbols.
[[nodiscard]] int RidLowerBound(const Genome& s, const Genome& p);

// REM_RUN for some run of the (unique) cycle packing of G(S, P), or nullopt
// if no cycle has a run.  The strings must not have replicas.
[[nodiscard]] std::optional<RemRunInsertion> FindRemRun(const Genome& s,
                                                        const Genome& p);

// Every REM_RUN the paper allows: in a cycle with several runs, any run read
// from either end (b is the black edge next to the red edge of the other
// genome); in a cycle with a single run, any black edge b of the other genome,
// walked in either direction.  Each one decreases lb by exactly one.
[[nodiscard]] std::vector<RemRunInsertion> AllRemRuns(const Genome& s,
                                                      const Genome& p);

struct RidResult {
    // L' (insertions in S), L''' (reversals), reversed L'' (deletions).
    std::vector<Operation> operations;
    std::size_t indels{};
    std::size_t reversals{};
    int lower_bound{};  // lb(S, P)
    // operations.size() == lower_bound, so the sequence is optimal.
    bool certified_optimal{};
};

// Algorithm 3 with an exact reversal solver (Hannenhalli–Pevzner): a sequence
// of reversals and indels transforming S into P, of length at most
// 1.5·d_RID(S, P) (Theorem 1).  The strings must not have replicas.
[[nodiscard]] RidResult ReversalIndelDistance(const Genome& s, const Genome& p);

struct ImprovedRidOptions {
    // Also try one insertion made of two runs (of the same genome), which can
    // merge two hurdles; REM_RUN alone cannot always reach the optimum.
    bool merge_runs = true;
    // Also try one insertion made of three runs (of the same genome).  Needed
    // on some instances with 5 hurdles (findings_rid.md 6.3); the number of
    // moves grows with the cube of the number of runs (about +10% time on the
    // hurdle-rich validation sets).
    bool merge_three_runs = true;
    // Budget (search states) for exploring moves tied for the best value.
    // Each state costs O(R^2 n) rollouts (R runs, n genes): lower it for
    // long genomes.
    std::size_t max_search_nodes = 20000;
    // Explore tied moves by limited discrepancy search (first the greedy
    // path, then every path leaving it at one tied move, then two, ...)
    // instead of depth-first.  Depth-first can spend the whole budget under
    // the first tied move (findings_rid.md 6.3).
    bool limited_discrepancy = true;
    // Then, while the result exceeds lb, look for a shorter sequence of the
    // same moves by branch and bound: lb is admissible, so states with
    // used + lb > bound are cut, and only moves lowering lb by one survive
    // when the bound is lb.  Moves are tried in the order of the ranking.
    // The ranking alone misses the optimum on some instances with four
    // hurdles (findings_rid.md 8.5).  Budget in search states; 0 disables.
    std::size_t max_bound_nodes = 5000;
};

// Algorithm 3 with searched choices (see docs/sequeira/findings_rid.md, 6).
// Moves: every allowed REM_RUN, every run block at any breakpoint and
// (optionally) every concatenation of two run blocks at any breakpoint.  Each
// move is ranked by 1 + the length of the default Algorithm 3 after it; the
// best move is followed and the moves tied with it are searched within
// `max_search_nodes`; then a branch and bound over the same moves looks for
// shorter sequences within `max_bound_nodes`.  The result is never longer
// than ReversalIndelDistance, is returned at once when that already meets the
// lower bound, and is certified optimal when it meets the lower bound.
[[nodiscard]] RidResult ImprovedReversalIndelDistance(
    const Genome& s, const Genome& p, const ImprovedRidOptions& options = {});

// Ortholog assignment: relabels S and P by a complete cycle packing so that
// matched occurrences share a fresh label and unmatched occurrences get
// labels of their own.  The result has no replicas, and its unique packing
// has the same cycles, so lb = (matched + 2) − 1 − g(H) for the gain
// g(H) = |H| − Σ λ(C).
struct ReplicaFreePair {
    Genome s;
    Genome p;
    std::size_t matched{};
};
[[nodiscard]] ReplicaFreePair RelabelByPacking(const Genome& s,
                                               const Genome& p,
                                               const CyclePacking& packing);

}  // namespace genome::sequeira

#endif
