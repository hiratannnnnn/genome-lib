#include <iostream>
#include <sstream>
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    long nodes = 0;
    std::cout << "tie-branching " << rid::TieBranchingMoves(s, p, &nodes) << " nodes " << nodes << '\n';
}
