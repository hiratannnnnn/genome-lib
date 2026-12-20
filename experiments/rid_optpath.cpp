// Print one optimal insertion-first solution (insertions, then reversals),
// with lb before/after each insertion and the default Algorithm 3 value.
#include <iostream>
#include <sstream>
#include "rid_moves.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const Str s0 = Parse(argv[1]), p0 = Parse(argv[2]);
    const int limit = std::atoi(argv[3]);  // a known upper bound
    int best = limit + 1;
    std::vector<std::pair<Str, Str>> path, best_path;
    std::unordered_map<std::pair<Str, Str>, int, rid::PairKey> seen;
    auto rec = [&](auto&& self, const Str& s, const Str& p, int used) -> void {
        if (used >= best) return;
        auto key = std::make_pair(s, p);
        if (auto it = seen.find(key); it != seen.end() && it->second <= used) return;
        if (seen.size() >= 4'000'000) seen.clear();
        seen[key] = used;
        path.push_back(key);
        const auto ms = rid::Missing(s, p), mp = rid::Missing(p, s);
        if (ms.empty() && mp.empty()) {
            const int t = used + rid::ReversalOnly(s, p);
            if (t < best) { best = t; best_path = path; }
        } else if (used + rid::LowerBound(s, p).lb < best) {
            rid::ForEachInsertion(s, ms, [&](const Str& s2) { self(self, s2, p, used + 1); });
            rid::ForEachInsertion(p, mp, [&](const Str& p2) { self(self, s, p2, used + 1); });
        }
        path.pop_back();
    };
    rec(rec, s0, p0, 0);
    std::cout << "best " << best << '\n';
    for (const auto& [s, p] : best_path) {
        const auto lbp = rid::LowerBound(s, p);
        std::cout << "lb " << lbp.lb << " lambda " << lbp.lambda << " alg3 " << rid::Alg3Total(s, p) << "  S="; Print(s);
        std::cout << " P="; Print(p); std::cout << '\n';
    }
}
