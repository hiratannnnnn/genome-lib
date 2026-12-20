// For the first step: list moves (mode 3, breakpoint positions) tied for the
// best 1 + Algorithm 3 value, with features and the greedy total after them.
#include <iostream>
#include <sstream>
#include "genome/sequeira/replica_free_diagram.hpp"
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    const genome::sequeira::ReplicaFreeDiagram d(s, p);
    int best = 1 << 29;
    std::vector<std::pair<Str, Str>> tied;
    rid::ForEachMoveSet(s, p, 3, [&](const Str& s2, const Str& p2) {
        const bool into_s = s2 != s;
        const Str& before = into_s ? s : p; const Str& after = into_s ? s2 : p2;
        std::size_t at = 0; while (at < before.size() && before[at] == after[at]) ++at;
        if (!d.IsBreakpoint(into_s ? genome::sequeira::GenomeSide::kS : genome::sequeira::GenomeSide::kP, at)) return;
        const int v = 1 + rid::Alg3Total(s2, p2);
        if (v < best) { best = v; tied.clear(); }
        if (v == best) tied.push_back({s2, p2});
    });
    std::cout << "best " << best << " tied " << tied.size() << '\n';
    auto value = [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); };
    for (const auto& [s2, p2] : tied) {
        const auto lbp = rid::LowerBound(s2, p2);
        const int g = 1 + rid::GreedyMoves(s2, p2, 3, value);
        const bool into_s = s2 != s;
        const Str& before = into_s ? s : p; const Str& after = into_s ? s2 : p2;
        std::size_t at = 0; while (at < before.size() && before[at] == after[at]) ++at;
        std::cout << (into_s ? "S" : "P") << " at " << at << " block ";
        Print(Str(after.begin() + static_cast<long>(at), after.begin() + static_cast<long>(at + after.size() - before.size())));
        std::cout << " lb " << lbp.lb << " lambda " << lbp.lambda << " greedy-after " << g << '\n';
    }
}
