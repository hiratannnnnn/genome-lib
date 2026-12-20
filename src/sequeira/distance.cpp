#include "genome/sequeira/distance.hpp"

#include <algorithm>
#include <limits>
#include <map>
#include <random>
#include <set>
#include <stdexcept>
#include <tuple>
#include <unordered_map>

#include "genome/algorithms/reversal.hpp"
#include "genome/sequeira/gain.hpp"
#include "genome/sequeira/random_packings.hpp"
#include "genome/sequeira/replica_free_diagram.hpp"

namespace genome::sequeira {

namespace {

std::vector<int> SignedValues(const Genome& genome) {
    std::vector<int> values(genome.Size());
    for (std::size_t i = 0; i < genome.Size(); ++i) {
        values[i] = genome.SignedGene(i);
    }
    return values;
}

void RequireNoReplicas(const Genome& genome) {
    std::set<int> labels;
    for (const Gene& gene : genome.Genes()) {
        if (!labels.insert(gene.label).second) {
            throw std::invalid_argument("strings must not have replicas");
        }
    }
}

// Without replicas the cycle packing is unique, so any BFS_PACK run finds it.
CyclePacking UniquePacking(const AdjacencyGraph& graph) {
    std::mt19937_64 rng(0);
    RandomPackingGenerator generator(graph, rng);
    CyclePacking packing(graph);
    generator.Complete(packing);
    return packing;
}

GenomeSide Opposite(GenomeSide side) {
    return side == GenomeSide::kS ? GenomeSide::kP : GenomeSide::kS;
}

struct RedStep {
    int label;
    int entry_extremity;  // -1 tail, +1 head
    int exit_extremity;
};

}  // namespace

std::vector<int> ApplyOperation(std::span<const int> values,
                                const Operation& operation) {
    std::vector<int> result(values.begin(), values.end());
    const auto at = [&](std::size_t index) {
        return result.begin() + static_cast<std::ptrdiff_t>(index);
    };
    switch (operation.kind) {
        case Operation::Kind::kReversal:
            if (operation.first > operation.last ||
                operation.last >= result.size()) {
                throw std::invalid_argument("reversal out of range");
            }
            std::reverse(at(operation.first), at(operation.last + 1));
            for (std::size_t i = operation.first; i <= operation.last; ++i) {
                result[i] = -result[i];
            }
            break;
        case Operation::Kind::kInsertion:
            if (operation.first > result.size()) {
                throw std::invalid_argument("insertion out of range");
            }
            result.insert(
                at(operation.first), operation.genes.begin(), operation.genes.end());
            break;
        case Operation::Kind::kDeletion:
            if (operation.first > operation.last ||
                operation.last >= result.size()) {
                throw std::invalid_argument("deletion out of range");
            }
            result.erase(at(operation.first), at(operation.last + 1));
            break;
    }
    return result;
}

std::vector<int> ApplyOperations(std::span<const int> values,
                                 std::span<const Operation> operations) {
    std::vector<int> result(values.begin(), values.end());
    for (const Operation& operation : operations) {
        result = ApplyOperation(result, operation);
    }
    return result;
}

int RidLowerBound(const Genome& s, const Genome& p) {
    RequireNoReplicas(s);
    RequireNoReplicas(p);
    std::size_t common = 2;  // the boundary symbols +0 and +(M+1)
    for (const Gene& gene : s.Genes()) {
        common += p.CountLabel(gene.label);
    }
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    const CyclePacking packing = UniquePacking(graph);
    return static_cast<int>(common) - 1 -
           static_cast<int>(packing.Cycles().size()) +
           static_cast<int>(TotalIndelPotential(packing));
}

namespace {

// The REM_RUN insertion for the run that starts after the black edge
// (cycle[black], cycle[black + 1]) when the cycle is walked in list order.
RemRunInsertion InsertionAt(const AdjacencyGraph& graph,
                            const CyclePacking& packing,
                            const std::vector<VertexId>& v,
                            std::size_t black,
                            GenomeSide run_side,
                            std::size_t s_size) {
    const std::size_t n = v.size();
    const GenomeSide target = Opposite(run_side);
    const VertexId u = v[black];
    const VertexId w = v[(black + 1) % n];
    std::vector<RedStep> run;
    for (std::size_t step = 0; step < n / 2; ++step) {
        const std::size_t i = (black + 1 + 2 * step) % n;
        const Edge& edge = graph.GetEdge(*packing.SelectedEdge(v[i]));
        if (edge.kind != EdgeKind::kRed) {
            continue;
        }
        if (edge.side != run_side) {
            break;
        }
        const Vertex& entry = graph.GetVertex(v[i]);
        const Vertex& exit = graph.GetVertex(v[(i + 1) % n]);
        run.push_back({entry.label, entry.extremity_sign, exit.extremity_sign});
    }
    RemRunInsertion insertion{target, 0, {}};
    if (u.value < w.value) {
        // u | Q_k ... Q_1 | w, each gene read from its exit extremity.
        for (auto it = run.rbegin(); it != run.rend(); ++it) {
            insertion.genes.push_back(it->exit_extremity < 0 ? it->label
                                                             : -it->label);
        }
    } else {
        // w | Q_1 ... Q_k | u, each gene read from its entry extremity.
        for (const RedStep& red : run) {
            insertion.genes.push_back(red.entry_extremity < 0 ? red.label
                                                              : -red.label);
        }
    }
    const std::size_t base = target == GenomeSide::kS ? 0 : 2 * s_size + 2;
    const std::size_t left = std::min(u.value, w.value) - base;
    insertion.position = left == 0 ? 0 : (left - 2) / 2 + 1;
    return insertion;
}

// Every REM_RUN allowed by the paper: in a multi-run cycle, any run read from
// either end; in a single-run cycle, any black edge of the other genome, in
// either walking direction.
std::vector<RemRunInsertion> RemRunsOf(const AdjacencyGraph& graph,
                                       const CyclePacking& packing,
                                       std::size_t s_size,
                                       bool first_only) {
    std::vector<RemRunInsertion> result;
    for (const AlternatingCycle& cycle : packing.Cycles()) {
        for (const bool reversed : {false, true}) {
            std::vector<VertexId> v = cycle.vertices;
            if (reversed) {
                std::reverse(v.begin(), v.end());
            }
            const std::size_t n = v.size();
            std::vector<std::pair<std::size_t, GenomeSide>> reds;
            for (std::size_t i = 1; i < n; i += 2) {
                const Edge& edge = graph.GetEdge(*packing.SelectedEdge(v[i]));
                if (edge.kind == EdgeKind::kRed) {
                    reds.emplace_back(i, edge.side);
                }
            }
            if (reds.empty()) {
                break;
            }
            bool multiple_runs = false;
            for (std::size_t k = 0; k < reds.size(); ++k) {
                const auto& next = reds[(k + 1) % reds.size()];
                if (reds[k].second != next.second) {
                    multiple_runs = true;
                    result.push_back(InsertionAt(graph, packing, v,
                                                 (reds[k].first + 1) % n,
                                                 next.second, s_size));
                    if (first_only) {
                        return result;
                    }
                }
            }
            if (!multiple_runs) {
                const GenomeSide run_side = reds.front().second;
                for (std::size_t k = 0; k < n; k += 2) {
                    if (graph.GetVertex(v[k]).side == Opposite(run_side)) {
                        result.push_back(InsertionAt(graph, packing, v, k,
                                                     run_side, s_size));
                        if (first_only) {
                            return result;
                        }
                    }
                }
            }
        }
    }
    return result;
}

}  // namespace

std::optional<RemRunInsertion> FindRemRun(const Genome& s, const Genome& p) {
    RequireNoReplicas(s);
    RequireNoReplicas(p);
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    const CyclePacking packing = UniquePacking(graph);
    std::vector<RemRunInsertion> runs =
        RemRunsOf(graph, packing, s.Size(), /*first_only=*/true);
    if (runs.empty()) {
        return std::nullopt;
    }
    return std::move(runs.front());
}

std::vector<RemRunInsertion> AllRemRuns(const Genome& s, const Genome& p) {
    RequireNoReplicas(s);
    RequireNoReplicas(p);
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    const CyclePacking packing = UniquePacking(graph);
    std::vector<RemRunInsertion> runs =
        RemRunsOf(graph, packing, s.Size(), /*first_only=*/false);
    // Two walks can give the same insertion; keep one copy.
    std::vector<RemRunInsertion> unique;
    for (RemRunInsertion& run : runs) {
        const bool seen = std::any_of(
            unique.begin(), unique.end(), [&](const RemRunInsertion& other) {
                return other.side == run.side &&
                       other.position == run.position &&
                       other.genes == run.genes;
            });
        if (!seen) {
            unique.push_back(std::move(run));
        }
    }
    return unique;
}

namespace {

// S' and P' with the same genes: S' relabeled so that P' is the identity.
std::vector<int> RelativePermutation(const std::vector<int>& s_values,
                                     const std::vector<int>& p_values) {
    std::unordered_map<int, int> rank;
    for (std::size_t i = 0; i < p_values.size(); ++i) {
        const int label = std::abs(p_values[i]);
        rank[label] = (p_values[i] > 0 ? 1 : -1) * static_cast<int>(i + 1);
    }
    if (rank.size() != s_values.size()) {
        throw std::logic_error("runs removed but gene sets differ");
    }
    std::vector<int> permutation(s_values.size());
    for (std::size_t i = 0; i < s_values.size(); ++i) {
        const auto found = rank.find(std::abs(s_values[i]));
        if (found == rank.end()) {
            throw std::logic_error("runs removed but gene sets differ");
        }
        permutation[i] = (s_values[i] > 0 ? 1 : -1) * found->second;
    }
    return permutation;
}

bool SameGenes(const std::vector<int>& s_values,
               const std::vector<int>& p_values) {
    std::set<int> a;
    std::set<int> b;
    for (const int x : s_values) {
        a.insert(std::abs(x));
    }
    for (const int x : p_values) {
        b.insert(std::abs(x));
    }
    return a == b;
}

// Insertions into S, an optimal reversal sorting of S' into P', then the
// insertions into P undone as deletions.
RidResult Assemble(int lower_bound,
                   const std::vector<Operation>& s_insertions,
                   const std::vector<Operation>& p_insertions,
                   const std::vector<int>& s_values,
                   const std::vector<int>& p_values) {
    const std::vector<algorithms::Reversal> reversals =
        algorithms::SortByReversals(RelativePermutation(s_values, p_values));
    RidResult result;
    result.lower_bound = lower_bound;
    result.operations = s_insertions;
    for (const algorithms::Reversal& reversal : reversals) {
        result.operations.push_back(
            {Operation::Kind::kReversal, reversal.first, reversal.last, {}});
    }
    for (auto it = p_insertions.rbegin(); it != p_insertions.rend(); ++it) {
        result.operations.push_back({Operation::Kind::kDeletion,
                                     it->first,
                                     it->first + it->genes.size() - 1,
                                     it->genes});
    }
    result.indels = s_insertions.size() + p_insertions.size();
    result.reversals = reversals.size();
    result.certified_optimal =
        static_cast<int>(result.operations.size()) == lower_bound;
    return result;
}

struct Candidate {
    GenomeSide side;
    std::size_t position;
    std::vector<int> genes;
};

// Length of Algorithm 3 from (s, p) with the first REM_RUN of the fast
// diagram at each step, without building sequences.
std::size_t Algorithm3Length(std::vector<int> s_values,
                             std::vector<int> p_values) {
    std::size_t steps = 0;
    while (true) {
        const std::vector<RemRunInsertion> step =
            ReplicaFreeDiagram(s_values, p_values).RemRuns(/*first_only=*/true);
        if (step.empty()) {
            break;
        }
        std::vector<int>& into =
            step.front().side == GenomeSide::kS ? s_values : p_values;
        into.insert(
            into.begin() + static_cast<std::ptrdiff_t>(step.front().position),
            step.front().genes.begin(), step.front().genes.end());
        ++steps;
    }
    return steps + algorithms::ReversalDistance(
                       RelativePermutation(s_values, p_values));
}

std::vector<int> Flipped(const std::vector<int>& genes) {
    std::vector<int> result(genes.rbegin(), genes.rend());
    for (int& x : result) {
        x = -x;
    }
    return result;
}

// Moves of the improved algorithm: every allowed REM_RUN, the block of a run
// (in any orientation found by REM_RUN) at any position, and, if
// `merge_runs`, two run blocks of the same genome concatenated into one
// insertion at any position (three with `merge_three_runs`).
std::vector<Candidate> Moves(const std::vector<int>& s_values,
                             const std::vector<int>& p_values,
                             const ImprovedRidOptions& options) {
    const ReplicaFreeDiagram diagram(s_values, p_values);
    const std::vector<RemRunInsertion> runs =
        diagram.RemRuns(/*first_only=*/false);
    std::vector<Candidate> moves;
    for (const RemRunInsertion& run : runs) {
        moves.push_back({run.side, run.position, run.genes});
    }
    // Distinct blocks per run (keyed by side and gene set).
    struct Blocks {
        GenomeSide side;
        std::set<int> labels;
        std::vector<std::vector<int>> orders;
    };
    std::vector<Blocks> blocks;
    for (const RemRunInsertion& run : runs) {
        std::set<int> labels;
        for (const int x : run.genes) {
            labels.insert(std::abs(x));
        }
        auto found = std::find_if(blocks.begin(), blocks.end(), [&](const Blocks& b) {
            return b.side == run.side && b.labels == labels;
        });
        if (found == blocks.end()) {
            blocks.push_back({run.side, labels, {}});
            found = blocks.end() - 1;
        }
        for (const std::vector<int>& order : {run.genes, Flipped(run.genes)}) {
            if (std::find(found->orders.begin(), found->orders.end(), order) ==
                found->orders.end()) {
                found->orders.push_back(order);
            }
        }
    }
    const auto place = [&](GenomeSide side, const std::vector<int>& genes) {
        const std::size_t size =
            side == GenomeSide::kS ? s_values.size() : p_values.size();
        for (std::size_t at = 0; at <= size; ++at) {
            // Cutting a conserved adjacency is never needed (checked against
            // the exact distance; see docs/sequeira/findings_rid.md).
            if (diagram.IsBreakpoint(side, at)) {
                moves.push_back({side, at, genes});
            }
        }
    };
    for (const Blocks& b : blocks) {
        for (const std::vector<int>& order : b.orders) {
            place(b.side, order);
        }
    }
    if (options.merge_runs) {
        for (std::size_t i = 0; i < blocks.size(); ++i) {
            for (std::size_t j = 0; j < blocks.size(); ++j) {
                if (i == j || blocks[i].side != blocks[j].side) {
                    continue;
                }
                for (const std::vector<int>& a : blocks[i].orders) {
                    for (const std::vector<int>& b : blocks[j].orders) {
                        std::vector<int> merged = a;
                        merged.insert(merged.end(), b.begin(), b.end());
                        place(blocks[i].side, merged);
                    }
                }
            }
        }
    }
    if (options.merge_three_runs) {
        for (std::size_t i = 0; i < blocks.size(); ++i) {
            for (std::size_t j = 0; j < blocks.size(); ++j) {
                for (std::size_t k = 0; k < blocks.size(); ++k) {
                    if (i == j || j == k || i == k ||
                        blocks[i].side != blocks[j].side ||
                        blocks[j].side != blocks[k].side) {
                        continue;
                    }
                    for (const std::vector<int>& a : blocks[i].orders) {
                        for (const std::vector<int>& b : blocks[j].orders) {
                            for (const std::vector<int>& c :
                                 blocks[k].orders) {
                                std::vector<int> merged = a;
                                merged.insert(merged.end(), b.begin(),
                                              b.end());
                                merged.insert(merged.end(), c.begin(),
                                              c.end());
                                place(blocks[i].side, merged);
                            }
                        }
                    }
                }
            }
        }
    }
    return moves;
}

}  // namespace

RidResult ReversalIndelDistance(const Genome& s, const Genome& p) {
    std::vector<int> s_values = SignedValues(s);
    std::vector<int> p_values = SignedValues(p);
    const int lower_bound = ReplicaFreeDiagram(s_values, p_values).LowerBound();
    std::vector<Operation> s_insertions;
    std::vector<Operation> p_insertions;

    int bound = lower_bound;
    while (true) {
        const std::vector<RemRunInsertion> steps =
            ReplicaFreeDiagram(s_values, p_values).RemRuns(/*first_only=*/true);
        if (steps.empty()) {
            break;
        }
        const RemRunInsertion& step = steps.front();
        const Operation insertion{Operation::Kind::kInsertion, step.position,
                                  step.position, step.genes};
        if (step.side == GenomeSide::kS) {
            s_values = ApplyOperation(s_values, insertion);
            s_insertions.push_back(insertion);
        } else {
            p_values = ApplyOperation(p_values, insertion);
            p_insertions.push_back(insertion);
        }
        // Lemma 1: every REM_RUN decreases lb by exactly one.
        const int next = ReplicaFreeDiagram(s_values, p_values).LowerBound();
        if (next + 1 != bound) {
            throw std::logic_error("REM_RUN did not decrease lb by one");
        }
        bound = next;
    }
    return Assemble(lower_bound, s_insertions, p_insertions, s_values,
                    p_values);
}

namespace {

// Depth-first search over the moves of the improved algorithm.  At each state
// the moves are ranked by 1 + (length of the default Algorithm 3 after them);
// the first best move is always followed (so the result is at least as good
// as the greedy), and the other moves tied for the best value are explored
// while the node budget lasts and the state's lower bound is not yet met.
class ImprovedSearch {
public:
    explicit ImprovedSearch(const ImprovedRidOptions& options)
        : options_(options) {}

    struct Entry {
        std::size_t total;              // best length found from this state
        std::optional<Candidate> move;  // its first insertion
    };

    Entry Solve(const std::vector<int>& s, const std::vector<int>& p) {
        const auto key = std::make_pair(s, p);
        if (const auto found = memo_.find(key); found != memo_.end()) {
            return found->second;
        }
        if (SameGenes(s, p)) {
            const Entry done{
                algorithms::ReversalDistance(RelativePermutation(s, p)),
                std::nullopt};
            memo_.emplace(key, done);
            return done;
        }
        ++nodes_;
        const std::size_t bound = static_cast<std::size_t>(
            std::max(0, ReplicaFreeDiagram(s, p).LowerBound()));
        std::size_t best_value = std::numeric_limits<std::size_t>::max();
        std::vector<Candidate> tied;
        for (const Candidate& move : Moves(s, p, options_)) {
            const auto [next_s, next_p] = Apply(s, p, move);
            // Every completion costs at least lb: prune by it first.
            const std::size_t next_bound = static_cast<std::size_t>(
                std::max(0, ReplicaFreeDiagram(next_s, next_p).LowerBound()));
            if (1 + next_bound > best_value) {
                continue;
            }
            const std::size_t value = 1 + Algorithm3Length(next_s, next_p);
            if (value < best_value) {
                best_value = value;
                tied.clear();
            }
            if (value == best_value) {
                tied.push_back(move);
            }
        }
        if (tied.empty()) {
            throw std::logic_error("no move removes a run");
        }
        Entry entry{std::numeric_limits<std::size_t>::max(), std::nullopt};
        for (std::size_t i = 0; i < tied.size(); ++i) {
            if (i > 0 && (nodes_ >= options_.max_search_nodes || entry.total <= bound)) {
                break;
            }
            const auto [next_s, next_p] = Apply(s, p, tied[i]);
            const Entry child = Solve(next_s, next_p);
            if (1 + child.total < entry.total) {
                entry = {1 + child.total, tied[i]};
            }
        }
        memo_.emplace(key, entry);
        return entry;
    }

    static std::pair<std::vector<int>, std::vector<int>> Apply(
        const std::vector<int>& s, const std::vector<int>& p,
        const Candidate& move) {
        std::pair<std::vector<int>, std::vector<int>> next{s, p};
        std::vector<int>& into =
            move.side == GenomeSide::kS ? next.first : next.second;
        into.insert(into.begin() + static_cast<std::ptrdiff_t>(move.position),
                    move.genes.begin(), move.genes.end());
        return next;
    }

private:
    ImprovedRidOptions options_;
    std::size_t nodes_ = 0;
    std::map<std::pair<std::vector<int>, std::vector<int>>, Entry> memo_;
};

// Limited discrepancy search over the same moves and ranking as
// ImprovedSearch.  Search(state, k) follows the first best move and allows at
// most k choices of another tied move on the way; Run tries k = 0, 1, 2, ...
// while the node budget lasts.  k = 0 is the greedy path, so the result is at
// least as good as the greedy.
class DiscrepancySearch {
public:
    explicit DiscrepancySearch(const ImprovedRidOptions& options)
        : options_(options) {}

    struct Result {
        std::size_t total;
        std::vector<Candidate> path;  // insertions, in order
    };

    Result Run(const std::vector<int>& s, const std::vector<int>& p) {
        const std::size_t bound = static_cast<std::size_t>(
            std::max(0, ReplicaFreeDiagram(s, p).LowerBound()));
        Result best = Search(s, p, 0);
        for (int k = 1; k <= kMaxDiscrepancies && best.total > bound &&
                        nodes_ < options_.max_search_nodes;
             ++k) {
            const std::size_t before = nodes_;
            Result next = Search(s, p, k);
            if (next.total < best.total) {
                best = std::move(next);
            }
            if (nodes_ == before) {
                break;  // nothing new within k discrepancies
            }
        }
        return best;
    }

private:
    static constexpr int kMaxDiscrepancies = 64;
    using State = std::pair<std::vector<int>, std::vector<int>>;

    struct Ranked {
        std::size_t bound;
        std::vector<Candidate> tied;  // moves with the best 1 + Algorithm 3
    };

    const Ranked& Rank(const State& state) {
        if (const auto found = ranked_.find(state); found != ranked_.end()) {
            return found->second;
        }
        ++nodes_;
        const auto& [s, p] = state;
        Ranked ranked{static_cast<std::size_t>(
                          std::max(0, ReplicaFreeDiagram(s, p).LowerBound())),
                      {}};
        std::size_t best_value = std::numeric_limits<std::size_t>::max();
        for (const Candidate& move : Moves(s, p, options_)) {
            const auto [next_s, next_p] = ImprovedSearch::Apply(s, p, move);
            const std::size_t next_bound = static_cast<std::size_t>(
                std::max(0, ReplicaFreeDiagram(next_s, next_p).LowerBound()));
            if (1 + next_bound > best_value) {
                continue;
            }
            const std::size_t value = 1 + Algorithm3Length(next_s, next_p);
            if (value < best_value) {
                best_value = value;
                ranked.tied.clear();
            }
            if (value == best_value) {
                ranked.tied.push_back(move);
            }
        }
        if (ranked.tied.empty()) {
            throw std::logic_error("no move removes a run");
        }
        return ranked_.emplace(state, std::move(ranked)).first->second;
    }

    Result Search(const std::vector<int>& s, const std::vector<int>& p,
                  int k) {
        State state{s, p};
        if (SameGenes(s, p)) {
            return {algorithms::ReversalDistance(RelativePermutation(s, p)),
                    {}};
        }
        const auto key = std::make_pair(state, k);
        if (const auto found = memo_.find(key); found != memo_.end()) {
            return found->second;
        }
        // std::map keeps references valid while the recursion inserts.
        const Ranked& ranked = Rank(state);
        Result best{std::numeric_limits<std::size_t>::max(), {}};
        for (std::size_t i = 0; i < ranked.tied.size(); ++i) {
            if (i > 0 && (k == 0 || best.total <= ranked.bound ||
                          nodes_ >= options_.max_search_nodes)) {
                break;
            }
            const auto [next_s, next_p] =
                ImprovedSearch::Apply(s, p, ranked.tied[i]);
            const Result child = Search(next_s, next_p, i == 0 ? k : k - 1);
            if (1 + child.total < best.total) {
                best.total = 1 + child.total;
                best.path.assign(1, ranked.tied[i]);
                best.path.insert(best.path.end(), child.path.begin(),
                                 child.path.end());
            }
        }
        memo_.emplace(key, best);
        return best;
    }

    ImprovedRidOptions options_;
    std::size_t nodes_ = 0;
    std::map<State, Ranked> ranked_;
    std::map<std::pair<State, int>, Result> memo_;
};

// A second admissible bound that sees hurdles: every solution sorts the common
// genes by its reversals (formal/GenomeLib/Contraction.lean,
// rid_reversals_common), and each genome with genes missing from the other
// needs at least one insertion.
std::size_t CommonReversalBound(const std::vector<int>& s,
                                const std::vector<int>& p) {
    std::set<int> in_s;
    std::set<int> in_p;
    for (const int x : s) {
        in_s.insert(std::abs(x));
    }
    for (const int x : p) {
        in_p.insert(std::abs(x));
    }
    std::vector<int> common_s;
    std::vector<int> common_p;
    for (const int x : s) {
        if (in_p.count(std::abs(x)) != 0) {
            common_s.push_back(x);
        }
    }
    for (const int x : p) {
        if (in_s.count(std::abs(x)) != 0) {
            common_p.push_back(x);
        }
    }
    const std::size_t indels = (common_s.size() < s.size() ? 1 : 0) +
                               (common_p.size() < p.size() ? 1 : 0);
    return indels + algorithms::ReversalDistance(
                        RelativePermutation(common_s, common_p));
}

// Branch and bound over the same moves: a sequence of insertions whose total
// (insertions + reversal distance at the end) is at most `bound`.  lb is
// admissible, so a state whose lb exceeds the remaining budget fails; failed
// (state, budget) pairs are remembered.  Moves are tried in the order of
// 1 + Algorithm 3.  Running out of the node budget is not a failure.
class BoundSearch {
public:
    explicit BoundSearch(const ImprovedRidOptions& options)
        : options_(options) {}

    std::optional<std::vector<Candidate>> Find(const std::vector<int>& s,
                                               const std::vector<int>& p,
                                               std::size_t bound) {
        std::vector<Candidate> path;
        if (Feasible(s, p, bound, path)) {
            return path;
        }
        return std::nullopt;
    }

    bool Exhausted() const { return nodes_ >= options_.max_bound_nodes; }

private:
    using State = std::pair<std::vector<int>, std::vector<int>>;

    bool Feasible(const std::vector<int>& s, const std::vector<int>& p,
                  std::size_t budget, std::vector<Candidate>& path) {
        if (SameGenes(s, p)) {
            return algorithms::ReversalDistance(RelativePermutation(s, p)) <=
                   budget;
        }
        const int lb = ReplicaFreeDiagram(s, p).LowerBound();
        if (lb > static_cast<int>(budget) || budget == 0) {
            return false;
        }
        auto key = std::make_pair(State{s, p}, budget);
        if (failed_.count(key) != 0 || Exhausted()) {
            return false;
        }
        if (CommonReversalBound(s, p) > budget) {
            failed_.insert(std::move(key));
            return false;
        }
        ++nodes_;
        std::vector<std::pair<std::size_t, Candidate>> order;
        for (const Candidate& move : Moves(s, p, options_)) {
            const auto [next_s, next_p] = ImprovedSearch::Apply(s, p, move);
            const int next_lb = ReplicaFreeDiagram(next_s, next_p).LowerBound();
            if (1 + static_cast<std::size_t>(std::max(0, next_lb)) > budget) {
                continue;
            }
            order.emplace_back(1 + Algorithm3Length(next_s, next_p), move);
        }
        std::stable_sort(order.begin(), order.end(),
                         [](const auto& a, const auto& b) {
                             return a.first < b.first;
                         });
        for (const auto& [value, move] : order) {
            const auto [next_s, next_p] = ImprovedSearch::Apply(s, p, move);
            path.push_back(move);
            if (Feasible(next_s, next_p, budget - 1, path)) {
                return true;
            }
            path.pop_back();
            if (Exhausted()) {
                return false;  // unknown, not failed
            }
        }
        failed_.insert(std::move(key));
        return false;
    }

    ImprovedRidOptions options_;
    std::size_t nodes_ = 0;
    std::set<std::pair<State, std::size_t>> failed_;
};

// Total cost of inserting `path` and then sorting by reversals.
std::size_t PathTotal(std::vector<int> s, std::vector<int> p,
                      const std::vector<Candidate>& path) {
    for (const Candidate& move : path) {
        std::tie(s, p) = ImprovedSearch::Apply(s, p, move);
    }
    return path.size() +
           algorithms::ReversalDistance(RelativePermutation(s, p));
}

}  // namespace

RidResult ImprovedReversalIndelDistance(const Genome& s,
                                        const Genome& p,
                                        const ImprovedRidOptions& options) {
    RidResult baseline = ReversalIndelDistance(s, p);
    if (baseline.certified_optimal) {
        return baseline;
    }
    std::vector<int> s_values = SignedValues(s);
    std::vector<int> p_values = SignedValues(p);
    std::vector<Candidate> path;
    if (options.limited_discrepancy) {
        path = DiscrepancySearch(options).Run(s_values, p_values).path;
    } else {
        ImprovedSearch search(options);
        (void)search.Solve(s_values, p_values);
        // Follow the best first moves stored in the memo.
        std::vector<int> s_now = s_values;
        std::vector<int> p_now = p_values;
        while (true) {
            const ImprovedSearch::Entry entry = search.Solve(s_now, p_now);
            if (!entry.move) {
                break;
            }
            path.push_back(*entry.move);
            std::tie(s_now, p_now) =
                ImprovedSearch::Apply(s_now, p_now, *entry.move);
        }
    }
    if (options.max_bound_nodes > 0) {
        const std::size_t lower = static_cast<std::size_t>(
            std::max(0, baseline.lower_bound));
        std::size_t total = std::min(PathTotal(s_values, p_values, path),
                                     baseline.operations.size());
        BoundSearch bound_search(options);
        while (total > lower && !bound_search.Exhausted()) {
            const auto shorter =
                bound_search.Find(s_values, p_values, total - 1);
            if (!shorter) {
                break;
            }
            path = *shorter;
            total = PathTotal(s_values, p_values, path);
        }
    }
    std::vector<Operation> s_insertions;
    std::vector<Operation> p_insertions;
    for (const Candidate& move : path) {
        const Operation insertion{Operation::Kind::kInsertion, move.position,
                                  move.position, move.genes};
        if (move.side == GenomeSide::kS) {
            s_values = ApplyOperation(s_values, insertion);
            s_insertions.push_back(insertion);
        } else {
            p_values = ApplyOperation(p_values, insertion);
            p_insertions.push_back(insertion);
        }
    }
    RidResult improved = Assemble(baseline.lower_bound, s_insertions,
                                  p_insertions, s_values, p_values);
    return improved.operations.size() <= baseline.operations.size()
               ? improved
               : baseline;
}

ReplicaFreePair RelabelByPacking(const Genome& s,
                                 const Genome& p,
                                 const CyclePacking& packing) {
    if (!packing.IsValidComplete() ||
        packing.GetGraph().GenomeSize(GenomeSide::kS) != s.Size() ||
        packing.GetGraph().GenomeSize(GenomeSide::kP) != p.Size()) {
        throw std::invalid_argument("expected a complete packing of G(S, P)");
    }
    constexpr int kUnassigned = 0;
    std::vector<int> s_labels(s.Size(), kUnassigned);
    std::vector<int> p_labels(p.Size(), kUnassigned);
    int next = 1;
    std::size_t matched = 0;
    for (std::size_t i = 0; i < s.Size(); ++i) {
        if (const auto partner =
                packing.Partner(GenomeSide::kS, OccurrenceIndex{i})) {
            s_labels[i] = next;
            p_labels[partner->value] = next;
            ++next;
            ++matched;
        }
    }
    const auto build = [&](const Genome& genome, std::vector<int>& labels) {
        std::vector<int> values(genome.Size());
        for (std::size_t i = 0; i < genome.Size(); ++i) {
            if (labels[i] == kUnassigned) {
                labels[i] = next++;
            }
            values[i] = genome.SignedGene(i) > 0 ? labels[i] : -labels[i];
        }
        return Genome::FromSigned(values);
    };
    Genome relabeled_s = build(s, s_labels);
    Genome relabeled_p = build(p, p_labels);
    return {std::move(relabeled_s), std::move(relabeled_p), matched};
}

}  // namespace genome::sequeira
