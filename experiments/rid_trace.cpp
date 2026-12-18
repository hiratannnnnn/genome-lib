// Trace the greedy (all positions) and mark insertions that cut a conserved adjacency.
#include <iostream>
#include <sstream>
#include "genome/sequeira/replica_free_diagram.hpp"
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    Str s = Parse(argv[1]), p = Parse(argv[2]);
    int used = 0;
    while (rid::LowerBound(s, p).lambda > 0) {
        int best = 1 << 29; Str bs, bp;
        rid::ForEachMoveSet(s, p, 3, [&](const Str& s2, const Str& p2) {
            const int v = rid::Alg3Total(s2, p2);
            if (v < best) { best = v; bs = s2; bp = p2; }
        });
        // find insertion position
        const bool into_s = bs != s;
        const Str& before = into_s ? s : p; const Str& after = into_s ? bs : bp;
        std::size_t at = 0; while (at < before.size() && before[at] == after[at]) ++at;
        const genome::sequeira::ReplicaFreeDiagram d(s, p);
        const bool bp_ok = d.IsBreakpoint(into_s ? genome::sequeira::GenomeSide::kS : genome::sequeira::GenomeSide::kP, at);
        std::cout << "step " << ++used << (into_s ? " S<- " : " P<- "); Print(after);
        std::cout << " at " << at << (bp_ok ? "" : "  [cuts conserved adjacency]") << " value " << 1 + best << '\n';
        s = bs; p = bp;
    }
    std::cout << "reversals " << rid::ReversalOnly(s, p) << " total " << used + rid::ReversalOnly(s, p) << '\n';
}
