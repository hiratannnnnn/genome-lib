// Is there a sequence of moves from move set `mode` (rid_moves.hpp), followed
// by optimal reversals, of total cost <= bound?  Tells a move set that is too
// small from a search that misses a good sequence.  Depth-first with the
// pruning used + lb > bound (every move lowers lb by at most one) and a set of
// states known to fail; the full table of OptOverMoves ran out of memory on
// 8 runs.  Usage: S P mode bound   (3 = up to two runs, 4 = three, m >= 5: m-1)
#include <chrono>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include "rid_moves.hpp"
using rid::Str;
static Str Parse(const std::string& t) {
    std::istringstream in(t);
    Str v;
    int x;
    while (in >> x) v.push_back(x);
    return v;
}
int main(int argc, char** argv) {
    if (argc < 5) {
        std::cerr << "usage: S P mode bound\n";
        return 1;
    }
    const int mode = std::atoi(argv[3]);
    const int bound = std::atoi(argv[4]);
    const auto t0 = std::chrono::steady_clock::now();
    // failed[b] = states that cannot finish within budget b.
    std::vector<std::unordered_set<std::pair<Str, Str>, rid::PairKey>> failed(
        static_cast<std::size_t>(bound) + 1);
    long nodes = 0;
    auto feasible = [&](auto&& self, const Str& s, const Str& p, int budget) -> bool {
        const rid::LbParts here = rid::LowerBound(s, p);
        if (here.lb > budget) return false;
        if (here.lambda == 0) return rid::ReversalOnly(s, p) <= budget;
        auto& f = failed[static_cast<std::size_t>(budget)];
        if (f.count({s, p})) return false;
        ++nodes;
        bool ok = false;
        rid::ForEachMoveSet(s, p, mode, [&](const Str& s2, const Str& p2) {
            if (!ok && budget >= 1) ok = self(self, s2, p2, budget - 1);
        });
        if (!ok) f.insert({s, p});
        return ok;
    };
    const bool ok = feasible(feasible, Parse(argv[1]), Parse(argv[2]), bound);
    std::cout << "mode " << mode << " total<=" << bound << " " << (ok ? "yes" : "no")
              << " nodes " << nodes << " t "
              << std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count()
              << "s" << std::endl;
}
