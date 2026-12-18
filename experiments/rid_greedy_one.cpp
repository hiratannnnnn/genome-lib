#include <iostream>
#include <sstream>
#include <chrono>
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    for (int mode = 1; mode <= 3; ++mode) {
        auto t0 = std::chrono::steady_clock::now();
        const int g = rid::GreedyMoves(s, p, mode, [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); });
        std::cout << "mode " << mode << " greedy " << g << " ms " << std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-t0).count() << std::endl;
    }
}
