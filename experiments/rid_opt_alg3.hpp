// "Best-choice Algorithm 3": over all sequences of single-block insertions
// (into S of P-only genes, or into P of S-only genes) that each decrease lb by
// one and end with no runs, minimise #insertions + reversal distance.
#ifndef GENOME_EXPERIMENTS_RID_OPT_ALG3_HPP
#define GENOME_EXPERIMENTS_RID_OPT_ALG3_HPP

#include <map>
#include <unordered_map>

#include "genome/algorithms/reversal.hpp"
#include "rid_exact.hpp"

namespace rid {

inline int ReversalOnly(const Str& s, const Str& p) {
    std::unordered_map<int, int> rank;
    for (std::size_t i = 0; i < p.size(); ++i)
        rank[std::abs(p[i])] = (p[i] > 0 ? 1 : -1) * static_cast<int>(i + 1);
    Str perm(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        perm[i] = (s[i] > 0 ? 1 : -1) * rank.at(std::abs(s[i]));
    return static_cast<int>(genome::algorithms::ReversalDistance(perm));
}

// Absent genes of `from` that may be inserted into `into`.
inline std::vector<int> Missing(const Str& into, const Str& from) {
    return POnly(into, from);
}

template <class F>
void ForEachInsertion(const Str& into, const std::vector<int>& absent, F&& visit) {
    std::vector<int> used(absent.size(), 0);
    Str block;
    auto rec = [&](auto&& self) -> void {
        if (!block.empty())
            for (std::size_t at = 0; at <= into.size(); ++at) {
                Str r = into;
                r.insert(r.begin() + static_cast<long>(at), block.begin(), block.end());
                visit(r);
            }
        for (std::size_t t = 0; t < absent.size(); ++t) {
            if (used[t]) continue;
            used[t] = 1;
            for (int sg : {1, -1}) {
                block.push_back(sg * absent[t]);
                self(self);
                block.pop_back();
            }
            used[t] = 0;
        }
    };
    rec(rec);
}

struct PairKey {
    std::size_t operator()(const std::pair<Str, Str>& v) const {
        return Key{}(v.first) * 31 + Key{}(v.second);
    }
};

// Returns min total; -1 if no run-removing sequence exists (should not happen).
inline int BestAlgorithm3(const Str& s0, const Str& p0) {
    std::unordered_map<std::pair<Str, Str>, int, PairKey> memo;
    auto solve = [&](auto&& self, const Str& s, const Str& p) -> int {
        const auto key = std::make_pair(s, p);
        if (auto it = memo.find(key); it != memo.end()) return it->second;
        const LbParts here = LowerBound(s, p);
        int best = 1 << 29;
        if (here.lambda == 0) {
            best = ReversalOnly(s, p);
        } else {
            ForEachInsertion(s, Missing(s, p), [&](const Str& s2) {
                if (LowerBound(s2, p).lb == here.lb - 1)
                    best = std::min(best, 1 + self(self, s2, p));
            });
            ForEachInsertion(p, Missing(p, s), [&](const Str& p2) {
                if (LowerBound(s, p2).lb == here.lb - 1)
                    best = std::min(best, 1 + self(self, s, p2));
            });
        }
        memo[key] = best;
        return best;
    };
    return solve(solve, s0, p0);
}


// Rollout policy: at each step take the lb-decreasing insertion whose
// completion by the default Algorithm 3 (`complete`) is shortest.
template <class Complete>
int RolloutAlgorithm3(Str s, Str p, Complete&& complete) {
    int used = 0;
    while (true) {
        const LbParts here = LowerBound(s, p);
        if (here.lambda == 0) return used + ReversalOnly(s, p);
        int best = 1 << 29;
        Str bs, bp;
        ForEachInsertion(s, Missing(s, p), [&](const Str& s2) {
            if (LowerBound(s2, p).lb != here.lb - 1) return;
            const int v = complete(s2, p);
            if (v < best) { best = v; bs = s2; bp = p; }
        });
        ForEachInsertion(p, Missing(p, s), [&](const Str& p2) {
            if (LowerBound(s, p2).lb != here.lb - 1) return;
            const int v = complete(s, p2);
            if (v < best) { best = v; bs = s; bp = p2; }
        });
        s = bs; p = bp; ++used;
    }
}

// Insertion-first normal form without the lb restriction: any insertions into
// S (P-only genes) and into P (S-only genes), then reversals.  Exhaustive with
// cost bound `limit`; returns min total or limit+1.
inline constexpr std::size_t kInsertionFirstMaxSeen = 4'000'000;
inline int InsertionFirst(const Str& s0, const Str& p0, int limit) {
    int best = limit + 1;
    std::unordered_map<std::pair<Str, Str>, int, PairKey> seen;
    auto rec = [&](auto&& self, const Str& s, const Str& p, int used) -> void {
        if (used >= best) return;
        auto key = std::make_pair(s, p);
        if (auto it = seen.find(key); it != seen.end() && it->second <= used) return;
        // `seen` only prunes, so dropping it is safe; this bounds memory
        // (an uncapped run of rid_validate gen 1 grew to 57GB).
        if (seen.size() >= kInsertionFirstMaxSeen) seen.clear();
        seen[key] = used;
        const auto ms = Missing(s, p), mp = Missing(p, s);
        if (ms.empty() && mp.empty()) {
            best = std::min(best, used + ReversalOnly(s, p));
            return;
        }
        // lb restricted to remaining: lower bound used + lb
        if (used + LowerBound(s, p).lb >= best) return;
        ForEachInsertion(s, ms, [&](const Str& s2) { self(self, s2, p, used + 1); });
        ForEachInsertion(p, mp, [&](const Str& p2) { self(self, s, p2, used + 1); });
    };
    rec(rec, s0, p0, 0);
    return best;
}

// Worst lb-decreasing insertion-first sequence (adversarial choices).
inline int WorstAlgorithm3(const Str& s0, const Str& p0) {
    std::unordered_map<std::pair<Str, Str>, int, PairKey> memo;
    auto solve = [&](auto&& self, const Str& s, const Str& p) -> int {
        const auto key = std::make_pair(s, p);
        if (auto it = memo.find(key); it != memo.end()) return it->second;
        const LbParts here = LowerBound(s, p);
        int worst = -1;
        if (here.lambda == 0) {
            worst = ReversalOnly(s, p);
        } else {
            ForEachInsertion(s, Missing(s, p), [&](const Str& s2) {
                if (LowerBound(s2, p).lb == here.lb - 1)
                    worst = std::max(worst, 1 + self(self, s2, p));
            });
            ForEachInsertion(p, Missing(p, s), [&](const Str& p2) {
                if (LowerBound(s, p2).lb == here.lb - 1)
                    worst = std::max(worst, 1 + self(self, s, p2));
            });
        }
        memo[key] = worst;
        return worst;
    };
    return solve(solve, s0, p0);
}

}  // namespace rid

#endif
