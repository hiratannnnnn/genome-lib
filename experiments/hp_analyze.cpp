#include <iostream>
#include <sstream>
#include "genome/algorithms/reversal.hpp"
int main(int argc, char** argv) {
    for (int k = 1; k < argc; ++k) {
        std::istringstream in(argv[k]); std::vector<int> v; int x; while (in >> x) v.push_back(x);
        const auto a = genome::algorithms::AnalyzeReversals(v);
        std::cout << "c=" << a.cycles << " h=" << a.hurdles << " f=" << a.fortress << " d=" << a.distance << '\n';
    }
}
