// Exact reversal+indel distance on small replica-free strings, for checking
// the claims of Siqueira et al. (2024), Sect. 5, by brute force.
#ifndef GENOME_EXPERIMENTS_RID_EXACT_HPP
#define GENOME_EXPERIMENTS_RID_EXACT_HPP

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace rid {

using Str = std::vector<int>;

// lb(S, P) = (|Σ_SP| + 2) − 1 − c + Σ λ(C), computed directly on the
// adjacency graph of two replica-free strings (boundaries +0, +(M+1)).
struct LbParts {
    int common;  // |Σ_SP| without boundaries
    int cycles;
    int lambda;
    int lb;
};

inline LbParts LowerBound(const Str& s, const Str& p) {
    int max_label = 0;
    for (int x : s) max_label = std::max(max_label, std::abs(x));
    for (int x : p) max_label = std::max(max_label, std::abs(x));
    Str g[2];
    g[0].push_back(0);
    g[0].insert(g[0].end(), s.begin(), s.end());
    g[0].push_back(max_label + 1);
    g[1].push_back(0);
    g[1].insert(g[1].end(), p.begin(), p.end());
    g[1].push_back(max_label + 1);
    std::vector<int> pos[2];
    for (int k = 0; k < 2; ++k) {
        pos[k].assign(max_label + 2, -1);
        for (int i = 0; i < static_cast<int>(g[k].size()); ++i)
            pos[k][std::abs(g[k][i])] = i;
    }
    int common = 0;
    for (int x : s)
        if (pos[1][std::abs(x)] >= 0) ++common;
    // vertex id: (k, i, side) -> index
    const int off = static_cast<int>(g[0].size()) * 2;
    auto id = [&](int k, int i, int side) { return (k ? off : 0) + 2 * i + side; };
    const int total = off + static_cast<int>(g[1].size()) * 2;
    std::vector<char> seen(total, 0);
    auto sign = [&](int k, int i) { return g[k][i] >= 0 ? 1 : -1; };
    // extremity: 0 tail, 1 head
    auto extremity = [&](int k, int i, int side) {
        return ((side == 0) == (sign(k, i) > 0)) ? 0 : 1;
    };
    int cycles = 0;
    int lambda = 0;
    for (int k0 = 0; k0 < 2; ++k0) {
        const int len = static_cast<int>(g[k0].size());
        for (int i0 = 0; i0 < len; ++i0) {
            for (int side0 = 0; side0 < 2; ++side0) {
                if ((i0 == 0 && side0 == 0) || (i0 == len - 1 && side0 == 1))
                    continue;
                if (seen[id(k0, i0, side0)]) continue;
                ++cycles;
                std::vector<int> reds;
                int k = k0, i = i0, side = side0;
                while (true) {
                    seen[id(k, i, side)] = 1;
                    // black edge
                    if (side == 1) { i = i + 1; side = 0; }
                    else { i = i - 1; side = 1; }
                    seen[id(k, i, side)] = 1;
                    // alt edge
                    const int label = std::abs(g[k][i]);
                    const int other = pos[1 - k][label];
                    if (other >= 0) {
                        const int e = extremity(k, i, side);
                        const int k2 = 1 - k;
                        const int side2 =
                            ((e == 0) == (sign(k2, other) > 0)) ? 0 : 1;
                        k = k2; i = other; side = side2;
                    } else {
                        reds.push_back(k);
                        side = 1 - side;
                    }
                    if (k == k0 && i == i0 && side == side0) break;
                }
                if (!reds.empty()) {
                    int changes = 0;
                    for (std::size_t t = 0; t < reds.size(); ++t)
                        changes += reds[t] != reds[(t + 1) % reds.size()];
                    const int runs = changes == 0 ? 1 : changes;
                    lambda += (runs + 2) / 2;
                }
            }
        }
    }
    return {common, cycles, lambda, common + 2 - 1 - cycles + lambda};
}

inline Str Reverse(const Str& v, int a, int b) {
    Str r = v;
    std::reverse(r.begin() + a, r.begin() + b + 1);
    for (int i = a; i <= b; ++i) r[i] = -r[i];
    return r;
}

// All strings reachable by one reversal, deletion of a block of S-only genes,
// or insertion of a block of absent P-only genes.
template <class F>
void ForEachMove(const Str& cur, const std::set<int>& p_labels,
                 const std::vector<int>& p_only, F&& visit) {
    const int n = static_cast<int>(cur.size());
    for (int a = 0; a < n; ++a)
        for (int b = a; b < n; ++b) visit(Reverse(cur, a, b));
    for (int a = 0; a < n; ++a) {
        for (int b = a; b < n; ++b) {
            if (p_labels.count(std::abs(cur[b]))) break;
            Str r = cur;
            r.erase(r.begin() + a, r.begin() + b + 1);
            visit(r);
        }
    }
    std::vector<int> absent;
    {
        std::set<int> present;
        for (int x : cur) present.insert(std::abs(x));
        for (int x : p_only)
            if (!present.count(x)) absent.push_back(x);
    }
    if (absent.empty()) return;
    // every ordered nonempty selection with signs
    std::vector<Str> blocks;
    std::vector<int> used(absent.size(), 0);
    Str block;
    auto rec = [&](auto&& self) -> void {
        if (!block.empty()) blocks.push_back(block);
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
    for (const Str& bl : blocks)
        for (int at = 0; at <= n; ++at) {
            Str r = cur;
            r.insert(r.begin() + at, bl.begin(), bl.end());
            visit(r);
        }
}

struct Key {
    std::size_t operator()(const Str& v) const {
        std::size_t h = 1469598103934665603ULL;
        for (int x : v) { h ^= static_cast<std::size_t>(x + 1000); h *= 1099511628211ULL; }
        return h;
    }
};

inline std::vector<int> POnly(const Str& s, const Str& p) {
    std::set<int> sl;
    for (int x : s) sl.insert(std::abs(x));
    std::vector<int> r;
    for (int x : p)
        if (!sl.count(std::abs(x))) r.push_back(std::abs(x));
    return r;
}

// Plain BFS (no heuristic); small instances only.
inline int BfsDistance(const Str& s, const Str& p, std::size_t limit = 20000000) {
    if (s == p) return 0;
    std::set<int> pl;
    for (int x : p) pl.insert(std::abs(x));
    const auto p_only = POnly(s, p);
    std::unordered_set<Str, Key> seen{s};
    std::vector<Str> frontier{s};
    for (int d = 1;; ++d) {
        std::vector<Str> next;
        bool found = false;
        for (const Str& cur : frontier) {
            ForEachMove(cur, pl, p_only, [&](Str r) {
                if (found) return;
                if (r == p) { found = true; return; }
                if (seen.insert(r).second) next.push_back(std::move(r));
            });
            if (found) return d;
        }
        if (next.empty() || seen.size() > limit) return -1;
        frontier = std::move(next);
    }
}

// IDA* with h = lb (admissible: lb is a lower bound, checked by BFS).
inline int IdaDistance(const Str& s, const Str& p) {
    std::set<int> pl;
    for (int x : p) pl.insert(std::abs(x));
    const auto p_only = POnly(s, p);
    int bound = LowerBound(s, p).lb;
    while (true) {
        int next_bound = 1 << 30;
        std::unordered_map<Str, int, Key> best_g;
        auto dfs = [&](auto&& self, const Str& cur, int g) -> bool {
            if (cur == p) return true;
            const int f = g + LowerBound(cur, p).lb;
            if (f > bound) { next_bound = std::min(next_bound, f); return false; }
            auto it = best_g.find(cur);
            if (it != best_g.end() && it->second <= g) return false;
            best_g[cur] = g;
            bool ok = false;
            ForEachMove(cur, pl, p_only, [&](Str r) {
                if (ok) return;
                if (self(self, r, g + 1)) ok = true;
            });
            return ok;
        };
        if (dfs(dfs, s, 0)) return bound;
        bound = next_bound;
    }
}

}  // namespace rid

#endif
