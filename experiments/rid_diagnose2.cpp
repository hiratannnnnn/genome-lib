// Diagnose a miss of the improved algorithm: which of the three suspects
// (search budget, breakpoint restriction, move set) explains it.
#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
#include "rid_moves.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    namespace sq = genome::sequeira;
    const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
    const int lib = static_cast<int>(sq::ImprovedReversalIndelDistance(gs, gp).operations.size());
    std::cout << "lb " << rid::LowerBound(s, p).lb << " lib " << lib << " exact " << rid::InsertionFirst(s, p, lib) << std::endl;
    for (std::size_t budget : {200000UL, 2000000UL}) {
        sq::ImprovedRidOptions o; o.max_search_nodes = budget;
        std::cout << "budget " << budget << ": " << sq::ImprovedReversalIndelDistance(gs, gp, o).operations.size() << std::endl;
    }
    std::cout << "greedy(any position, moves3) " << rid::GreedyMoves(s, p, 3, [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); }) << std::endl;
    std::cout << "opt-over-moves3 " << rid::OptOverMoves(s, p, 3) << std::endl;
}
