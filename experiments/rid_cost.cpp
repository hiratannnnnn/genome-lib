// Cost of one ranking step of the improved algorithm on a large instance:
// number of runs, of candidate moves (mode 3 and 4, any position), and the
// time of lb and of the default Algorithm 3 per candidate.  Usage: S P
#include <chrono>
#include <iostream>
#include <sstream>
#include "rid_moves.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    const auto lbp = rid::LowerBound(s, p);
    std::cout << "n " << s.size() << " lb " << lbp.lb << " lambda " << lbp.lambda << " alg3 " << rid::Alg3Total(s, p) << std::endl;
    for (int mode : {1, 2, 3}) {
        long count = 0;
        rid::ForEachMoveSet(s, p, mode, [&](const Str&, const Str&) { ++count; });
        std::cout << "mode " << mode << " candidates " << count << std::endl;
    }
    using Clock = std::chrono::steady_clock;
    auto t0 = Clock::now();
    for (int i = 0; i < 100; ++i) (void)rid::LowerBound(s, p);
    std::cout << "lb " << std::chrono::duration<double>(Clock::now() - t0).count() / 100 * 1e3 << " ms" << std::endl;
    t0 = Clock::now();
    for (int i = 0; i < 10; ++i) (void)rid::Alg3Total(s, p);
    std::cout << "alg3 " << std::chrono::duration<double>(Clock::now() - t0).count() / 10 * 1e3 << " ms" << std::endl;
}
