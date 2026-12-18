#include <iostream>
#include <random>
#include <algorithm>
#include "genome/algorithms/reversal.hpp"
int main(int, char** argv) {
    const int n = std::atoi(argv[1]); std::mt19937_64 rng(std::atoll(argv[2]));
    // build from framed pieces: super hurdle = hurdle nested inside an unoriented protector
    for (long t = 0; t < 50000000; ++t) {
        std::vector<int> v(n); for (int i = 0; i < n; ++i) v[i] = i + 1;
        std::shuffle(v.begin(), v.end(), rng);
        const auto a = genome::algorithms::AnalyzeReversals(v);
        if (a.fortress) { for (int x : v) std::cout << x << ' '; std::cout << " h=" << a.hurdles << " d=" << a.distance << '\n'; return 0; }
    }
}
