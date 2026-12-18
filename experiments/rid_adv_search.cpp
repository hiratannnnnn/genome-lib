// Random search for instances where adversarial REM_RUN-like choices
// (worst lb-decreasing insertion sequence) exceed the exact distance by >= 2.
#include <iostream>
#include <random>
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]), c = std::atoi(argv[2]), b = std::atoi(argv[3]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    std::map<int, long> excess;
    double worst_ratio = 0;
    for (int t = 0; t < trials; ++t) {
        Str s, p;
        for (int x = 1; x <= c; ++x) { s.push_back(x); p.push_back(x); }
        std::shuffle(s.begin(), s.end(), rng);
        for (int& x : s) if (rng() & 1) x = -x;
        for (int e = 1; e <= b; ++e)
            p.insert(p.begin() + static_cast<long>(rng() % (p.size() + 1)), (rng() & 1 ? 1 : -1) * (c + e));
        const int lb = rid::LowerBound(s, p).lb;
        const int w = rid::WorstAlgorithm3(s, p);
        if (w - lb < 2) { excess[w - lb]++; continue; }
        const int d = rid::IdaDistance(s, p);
        excess[w - d]++;
        const double r = double(w) / d;
        if (w - d >= 2 || r > worst_ratio) {
            worst_ratio = std::max(worst_ratio, r);
            std::cout << "worst=" << w << " d=" << d << " lb=" << lb << " S="; Print(s);
            std::cout << " P="; Print(p); std::cout << std::endl;
        }
    }
    for (auto [k, v] : excess) std::cout << "excess>= " << k << ": " << v << '\n';
}
