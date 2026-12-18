// Check: insertion-first normal form (any insertions, then reversals) = d.
#include <iostream>
#include <random>
#include "rid_opt_alg3.hpp"
using rid::Str;
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]), c = std::atoi(argv[2]), e = std::atoi(argv[3]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    int bad = 0, gap_cases = 0;
    for (int t = 0; t < trials; ++t) {
        Str s, p;
        for (int x = 1; x <= c; ++x) { s.push_back(x); p.push_back(x); }
        std::shuffle(s.begin(), s.end(), rng);
        for (int& x : s) if (rng() % 3 == 0) x = -x;
        for (int k = 1; k <= e; ++k) {
            Str& v = (rng() & 1) ? s : p;
            v.insert(v.begin() + static_cast<long>(rng() % (v.size() + 1)), (rng() & 1 ? 1 : -1) * (c + k));
        }
        const int d = rid::IdaDistance(s, p);
        const int nf = rid::InsertionFirst(s, p, d + 1);
        bad += nf != d;
        gap_cases += rid::BestAlgorithm3(s, p) != d;
    }
    std::cout << "trials " << trials << " normal-form!=d " << bad << " remrun-best!=d " << gap_cases << '\n';
}
