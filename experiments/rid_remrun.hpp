// Exact enumeration of the REM_RUN choices allowed by Siqueira et al. (2024):
// a run R of reds of one genome is inserted (as one block with all genes of R)
// into the other genome at
//   - multi-run cycle: the black edge right after the red edge r preceding R,
//     or (walking the other way) right before the red edge following R;
//   - single-run cycle: any black edge of the target genome in the cycle.
// Order/signs are then forced by requiring lb to drop by one (Lemma 1).
#ifndef GENOME_EXPERIMENTS_RID_REMRUN_HPP
#define GENOME_EXPERIMENTS_RID_REMRUN_HPP

#include "rid_opt_alg3.hpp"

namespace rid {

struct RunChoice {
    int target;                  // 0: insert into S, 1: into P
    std::set<int> genes;         // labels of the run
    std::set<int> positions;     // allowed insertion indices in the target string
};

inline std::vector<RunChoice> RemRunChoices(const Str& s, const Str& p) {
    int max_label = 0;
    for (int x : s) max_label = std::max(max_label, std::abs(x));
    for (int x : p) max_label = std::max(max_label, std::abs(x));
    Str g[2];
    for (int k = 0; k < 2; ++k) {
        const Str& src = k ? p : s;
        g[k].push_back(0);
        g[k].insert(g[k].end(), src.begin(), src.end());
        g[k].push_back(max_label + 1);
    }
    std::vector<int> pos[2];
    for (int k = 0; k < 2; ++k) {
        pos[k].assign(max_label + 2, -1);
        for (int i = 0; i < static_cast<int>(g[k].size()); ++i) pos[k][std::abs(g[k][i])] = i;
    }
    const int off = static_cast<int>(g[0].size()) * 2;
    auto id = [&](int k, int i, int side) { return (k ? off : 0) + 2 * i + side; };
    std::vector<char> seen(off + static_cast<int>(g[1].size()) * 2, 0);
    auto sign = [&](int k, int i) { return g[k][i] >= 0 ? 1 : -1; };
    std::vector<RunChoice> result;
    struct Step { int black_side, black_left; int red_side; int red_label; };  // red_side -1: gray
    for (int k0 = 0; k0 < 2; ++k0) {
        const int len = static_cast<int>(g[k0].size());
        for (int i0 = 0; i0 < len; ++i0)
            for (int side0 = 0; side0 < 2; ++side0) {
                if ((i0 == 0 && side0 == 0) || (i0 == len - 1 && side0 == 1)) continue;
                if (seen[id(k0, i0, side0)]) continue;
                std::vector<Step> steps;
                int k = k0, i = i0, side = side0;
                while (true) {
                    seen[id(k, i, side)] = 1;
                    Step st{};
                    st.black_side = k;
                    if (side == 1) { st.black_left = i; i = i + 1; side = 0; }
                    else { st.black_left = i - 1; i = i - 1; side = 1; }
                    seen[id(k, i, side)] = 1;
                    const int label = std::abs(g[k][i]);
                    const int other = pos[1 - k][label];
                    if (other >= 0) {
                        const int e = ((side == 0) == (sign(k, i) > 0)) ? 0 : 1;
                        const int k2 = 1 - k;
                        side = ((e == 0) == (sign(k2, other) > 0)) ? 0 : 1;
                        k = k2; i = other;
                        st.red_side = -1; st.red_label = 0;
                    } else {
                        st.red_side = k; st.red_label = label;
                        side = 1 - side;
                    }
                    steps.push_back(st);
                    if (k == k0 && i == i0 && side == side0) break;
                }
                std::vector<int> reds;
                for (int t = 0; t < static_cast<int>(steps.size()); ++t)
                    if (steps[t].red_side >= 0) reds.push_back(t);
                if (reds.empty()) continue;
                bool single = true;
                for (int t : reds) single &= steps[t].red_side == steps[reds[0]].red_side;
                const int n = static_cast<int>(steps.size());
                if (single) {
                    RunChoice c;
                    c.target = 1 - steps[reds[0]].red_side;
                    for (int t : reds) c.genes.insert(steps[t].red_label);
                    for (const Step& st : steps)
                        if (st.black_side == c.target) c.positions.insert(st.black_left);
                    result.push_back(c);
                    continue;
                }
                // multi-run: groups of consecutive same-side reds
                const int m = static_cast<int>(reds.size());
                for (int a = 0; a < m; ++a) {
                    const int prev = reds[(a + m - 1) % m];
                    if (steps[prev].red_side == steps[reds[a]].red_side) continue;  // not a run start
                    RunChoice c;
                    const int side_r = steps[reds[a]].red_side;
                    c.target = 1 - side_r;
                    int b = a;
                    while (steps[reds[b % m]].red_side == side_r) {
                        c.genes.insert(steps[reds[b % m]].red_label);
                        ++b;
                    }
                    const int next = reds[b % m];
                    // black edge right after `prev` and right at `next` (step = black then alt)
                    c.positions.insert(steps[(prev + 1) % n].black_left);
                    c.positions.insert(steps[next].black_left);
                    result.push_back(c);
                }
            }
    }
    return result;
}

// All (s', p') reachable by one REM_RUN allowed by the paper.
template <class F>
void ForEachRemRun(const Str& s, const Str& p, F&& visit) {
    const int lb = LowerBound(s, p).lb;
    for (const RunChoice& c : RemRunChoices(s, p)) {
        const Str& into = c.target ? p : s;
        std::vector<int> genes(c.genes.begin(), c.genes.end());
        std::sort(genes.begin(), genes.end());
        std::set<Str> done;
        do {
            const int len = static_cast<int>(genes.size());
            for (int mask = 0; mask < (1 << len); ++mask) {
                Str block = genes;
                for (int t = 0; t < len; ++t) if (mask >> t & 1) block[t] = -block[t];
                for (int at : c.positions) {
                    Str r = into;
                    r.insert(r.begin() + at, block.begin(), block.end());
                    const bool ok = c.target ? LowerBound(s, r).lb == lb - 1 : LowerBound(r, p).lb == lb - 1;
                    if (ok && done.insert(r).second) {
                        if (c.target) visit(s, r); else visit(r, p);
                    }
                }
            }
        } while (std::next_permutation(genes.begin(), genes.end()));
    }
}

// Range of totals of Algorithm 3 over all allowed REM_RUN choices (exact R_ALG).
inline std::pair<int, int> RemRunRange(const Str& s0, const Str& p0) {
    std::unordered_map<std::pair<Str, Str>, std::pair<int, int>, PairKey> memo;
    auto solve = [&](auto&& self, const Str& s, const Str& p) -> std::pair<int, int> {
        const auto key = std::make_pair(s, p);
        if (auto it = memo.find(key); it != memo.end()) return it->second;
        std::pair<int, int> r{1 << 29, -1};
        if (LowerBound(s, p).lambda == 0) {
            const int v = ReversalOnly(s, p);
            r = {v, v};
        } else {
            ForEachRemRun(s, p, [&](const Str& s2, const Str& p2) {
                const auto sub = self(self, s2, p2);
                r.first = std::min(r.first, 1 + sub.first);
                r.second = std::max(r.second, 1 + sub.second);
            });
        }
        memo[key] = r;
        return r;
    };
    return solve(solve, s0, p0);
}

}  // namespace rid

#endif
