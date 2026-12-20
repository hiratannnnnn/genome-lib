// Candidate move sets for an improved Algorithm 3 (insertion-first normal
// form).  A "run block" is the gene sequence that some allowed REM_RUN inserts
// for a run (and its reversed-negated copy).
#ifndef GENOME_EXPERIMENTS_RID_MOVES_HPP
#define GENOME_EXPERIMENTS_RID_MOVES_HPP

#include "rid_remrun.hpp"

namespace rid {

struct RunBlocks {
    int target;
    std::vector<Str> blocks;  // distinct orientations/orders of the run
};

inline Str Flip(const Str& b) {
    Str r(b.rbegin(), b.rend());
    for (int& x : r) x = -x;
    return r;
}

inline std::vector<RunBlocks> AllRunBlocks(const Str& s, const Str& p) {
    std::vector<RunBlocks> out;
    const int lb = LowerBound(s, p).lb;
    for (const RunChoice& c : RemRunChoices(s, p)) {
        const Str& into = c.target ? p : s;
        std::vector<int> genes(c.genes.begin(), c.genes.end());
        std::set<Str> found;
        std::sort(genes.begin(), genes.end());
        do {
            const int len = static_cast<int>(genes.size());
            for (int mask = 0; mask < (1 << len); ++mask) {
                Str block = genes;
                for (int t = 0; t < len; ++t) if (mask >> t & 1) block[t] = -block[t];
                for (int at : c.positions) {
                    Str r = into;
                    r.insert(r.begin() + at, block.begin(), block.end());
                    const int v = c.target ? LowerBound(s, r).lb : LowerBound(r, p).lb;
                    if (v == lb - 1) { found.insert(block); found.insert(Flip(block)); }
                }
            }
        } while (std::next_permutation(genes.begin(), genes.end()));
        out.push_back({c.target, std::vector<Str>(found.begin(), found.end())});
    }
    return out;
}

// Move set: mode 1 = paper REM_RUN only; 2 = + any run block anywhere;
// 3 = + concatenation of two run blocks (same target) anywhere.
// 4 = + concatenation of three run blocks (see the end of the function).
// m >= 5 = + concatenations of up to m-1 run blocks.
template <class F>
void ForEachMoveSet(const Str& s, const Str& p, int mode, F&& visit) {
    ForEachRemRun(s, p, visit);
    if (mode < 2) return;
    const auto runs = AllRunBlocks(s, p);
    auto place = [&](int target, const Str& block) {
        const Str& into = target ? p : s;
        for (std::size_t at = 0; at <= into.size(); ++at) {
            Str r = into;
            r.insert(r.begin() + static_cast<long>(at), block.begin(), block.end());
            if (target) visit(s, r); else visit(r, p);
        }
    };
    for (const auto& rb : runs)
        for (const Str& b : rb.blocks) place(rb.target, b);
    if (mode < 3) return;
    for (std::size_t i = 0; i < runs.size(); ++i)
        for (std::size_t j = 0; j < runs.size(); ++j) {
            if (i == j || runs[i].target != runs[j].target) continue;
            for (const Str& a : runs[i].blocks)
                for (const Str& b : runs[j].blocks) {
                    Str ab = a;
                    ab.insert(ab.end(), b.begin(), b.end());
                    place(runs[i].target, ab);
                }
        }
    if (mode < 4) return;
    // 4 = + concatenation of three run blocks (same target) anywhere.
    for (std::size_t i = 0; i < runs.size(); ++i)
        for (std::size_t j = 0; j < runs.size(); ++j)
            for (std::size_t k = 0; k < runs.size(); ++k) {
                if (i == j || j == k || i == k) continue;
                if (runs[i].target != runs[j].target || runs[j].target != runs[k].target) continue;
                for (const Str& a : runs[i].blocks)
                    for (const Str& b : runs[j].blocks)
                        for (const Str& c : runs[k].blocks) {
                            Str abc = a;
                            abc.insert(abc.end(), b.begin(), b.end());
                            abc.insert(abc.end(), c.begin(), c.end());
                            place(runs[i].target, abc);
                        }
            }
    // mode m >= 5 = + concatenations of 4 .. m-1 distinct run blocks.
    for (int len = 4; len < mode; ++len) {
        std::vector<int> used(runs.size(), 0);
        Str block;
        auto rec = [&](auto&& self, int depth, int target) -> void {
            if (depth == len) { place(target, block); return; }
            for (std::size_t r = 0; r < runs.size(); ++r) {
                if (used[r] || (depth > 0 && runs[r].target != target)) continue;
                used[r] = 1;
                for (const Str& b : runs[r].blocks) {
                    const std::size_t keep = block.size();
                    block.insert(block.end(), b.begin(), b.end());
                    self(self, depth + 1, runs[r].target);
                    block.resize(keep);
                }
                used[r] = 0;
            }
        };
        rec(rec, 0, 0);
    }
}

inline int OptOverMoves(const Str& s0, const Str& p0, int mode) {
    std::unordered_map<std::pair<Str, Str>, int, PairKey> memo;
    auto solve = [&](auto&& self, const Str& s, const Str& p) -> int {
        const auto key = std::make_pair(s, p);
        if (auto it = memo.find(key); it != memo.end()) return it->second;
        int best = 1 << 29;
        if (LowerBound(s, p).lambda == 0) {
            best = ReversalOnly(s, p);
        } else {
            memo[key] = best;  // guard
            ForEachMoveSet(s, p, mode, [&](const Str& s2, const Str& p2) {
                best = std::min(best, 1 + self(self, s2, p2));
            });
        }
        memo[key] = best;
        return best;
    };
    return solve(solve, s0, p0);
}

// Default Algorithm 3 value: REM_RUN at the first allowed choice, then HP.
inline int Alg3Value(Str s, Str p) {
    while (LowerBound(s, p).lambda > 0) {
        bool moved = false;
        Str ns, np;
        ForEachRemRun(s, p, [&](const Str& s2, const Str& p2) {
            if (moved) return;
            ns = s2; np = p2; moved = true;
        });
        if (!moved) return 1 << 29;
        s = ns; p = np;
    }
    return ReversalOnly(s, p);
}

// Greedy: at each step the move (from `mode`) minimising 1 + value(next).
template <class Value>
int GreedyMoves(Str s, Str p, int mode, Value&& value) {
    int used = 0;
    while (LowerBound(s, p).lambda > 0) {
        int best = 1 << 29;
        Str bs, bp;
        ForEachMoveSet(s, p, mode, [&](const Str& s2, const Str& p2) {
            const int v = value(s2, p2);
            if (v < best) { best = v; bs = s2; bp = p2; }
        });
        s = bs; p = bp; ++used;
    }
    return used + ReversalOnly(s, p);
}

// Count inserted operations too: value of the default Algorithm 3 counts the
// remaining REM_RUNs, so 1 + value(next) estimates the total from here.
inline int Alg3Total(const Str& s, const Str& p) {
    int steps = 0;
    Str a = s, b = p;
    while (LowerBound(a, b).lambda > 0) {
        bool moved = false;
        Str ns, np;
        ForEachRemRun(a, b, [&](const Str& s2, const Str& p2) {
            if (moved) return;
            ns = s2; np = p2; moved = true;
        });
        if (!moved) return 1 << 29;
        a = ns; b = np;
        ++steps;
    }
    return steps + ReversalOnly(a, b);
}

// Greedy that branches on every move tied for the best rollout value.
inline int TieBranchingMoves(const Str& s0, const Str& p0, long* nodes = nullptr) {
    std::unordered_map<std::pair<Str, Str>, int, PairKey> memo;
    const int target = LowerBound(s0, p0).lb;
    int best_total = 1 << 29;
    auto solve = [&](auto&& self, const Str& s, const Str& p) -> int {
        const auto key = std::make_pair(s, p);
        if (auto it = memo.find(key); it != memo.end()) return it->second;
        if (nodes) ++*nodes;
        int result;
        if (LowerBound(s, p).lambda == 0) {
            result = ReversalOnly(s, p);
        } else {
            int best = 1 << 29;
            std::vector<std::pair<Str, Str>> tied;
            ForEachMoveSet(s, p, 3, [&](const Str& s2, const Str& p2) {
                const int v = 1 + Alg3Total(s2, p2);
                if (v < best) { best = v; tied.clear(); }
                if (v == best) tied.emplace_back(s2, p2);
            });
            result = best;
            for (const auto& [s2, p2] : tied) {
                result = std::min(result, 1 + self(self, s2, p2));
                if (result <= LowerBound(s, p).lb) break;
            }
        }
        memo[key] = result;
        (void)target; (void)best_total;
        return result;
    };
    return solve(solve, s0, p0);
}

}  // namespace rid

#endif
