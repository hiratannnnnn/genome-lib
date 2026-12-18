// Random search: max over paper-allowed REM_RUN choices of Algorithm 3 vs d.
#include <iostream>
#include <random>
#include "rid_remrun.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]), c = std::atoi(argv[2]), b = std::atoi(argv[3]);
    const int need = std::atoi(argv[5]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    double best_ratio = 0;
    for (int t = 0; t < trials; ++t) {
        Str s, p;
        for (int x = 1; x <= c; ++x) { s.push_back(x); p.push_back(x); }
        std::shuffle(s.begin(), s.end(), rng);
        for (int& x : s) if (rng() & 1) x = -x;
        for (int e = 1; e <= b; ++e)
            p.insert(p.begin() + static_cast<long>(rng() % (p.size() + 1)), (rng() & 1 ? 1 : -1) * (c + e));
        const int lb = rid::LowerBound(s, p).lb;
        const auto [lo, hi] = rid::RemRunRange(s, p);
        if (hi - lb < need) continue;
        const int d = lo == lb ? lb : rid::IdaDistance(s, p);
        const double r = double(hi) / d;
        if (r > best_ratio) {
            best_ratio = r;
            std::cout << "alg3-worst " << hi << " d " << d << " lb " << lb << " ratio " << r << " S="; Print(s);
            std::cout << " P="; Print(p); std::cout << std::endl;
        }
    }
}
