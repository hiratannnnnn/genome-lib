// Diagnose a miss of the improved algorithm.
#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    const int lib = static_cast<int>(genome::sequeira::ImprovedReversalIndelDistance(genome::Genome::FromSigned(s), genome::Genome::FromSigned(p)).operations.size());
    std::cout << "lb " << rid::LowerBound(s, p).lb << " lib " << lib << std::flush;
    std::cout << " exact " << rid::InsertionFirst(s, p, lib) << std::flush;
    std::cout << " greedy(no breakpoint restriction) " << rid::GreedyMoves(s, p, 3, [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); }) << std::flush;
    std::cout << " opt-over-moves3 " << rid::OptOverMoves(s, p, 3) << std::endl;
}
