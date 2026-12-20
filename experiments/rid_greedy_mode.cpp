// Greedy over move set `mode` (rid_moves.hpp), each move valued by
// 1 + default Algorithm 3: prints the total.  Usage: S P mode
#include <iostream>
#include <sstream>
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    std::cout << "mode " << argv[3] << " greedy " << rid::GreedyMoves(s, p, std::atoi(argv[3]), [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); }) << std::endl;
}
