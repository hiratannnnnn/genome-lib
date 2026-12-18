// Reverse search for bad REM_RUN choices: take a signed permutation pi (the
// final S' against P' = identity) with h hurdles and a contiguous block Q of
// pi; S = pi without Q, P = identity.  Keep instances where inserting Q back is
// an allowed REM_RUN and some other allowed choice reaches lb.
#include <iostream>
#include <random>
#include "genome/algorithms/reversal.hpp"
#include "rid_remrun.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const long trials = std::atol(argv[1]);
    const int n = std::atoi(argv[2]), k = std::atoi(argv[3]), min_h = std::atoi(argv[5]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    double best = 0;
    Str pi(n);
    for (long t = 0; t < trials; ++t) {
        for (int i = 0; i < n; ++i) pi[i] = i + 1;
        std::shuffle(pi.begin(), pi.end(), rng);
        for (int& x : pi) if (rng() % std::atoi(argv[6]) == 0) x = -x;
        const auto a = genome::algorithms::AnalyzeReversals(pi);
        if (static_cast<int>(a.hurdles) < min_h) continue;
        for (int at = 0; at + k <= n; ++at) {
            Str s;
            for (int i = 0; i < n; ++i) if (i < at || i >= at + k) s.push_back(pi[i]);
            Str p(n);
            for (int i = 0; i < n; ++i) p[i] = i + 1;
            // relabel is unnecessary: labels unique.  Q must be one allowed REM_RUN.
            bool allowed = false;
            rid::ForEachRemRun(s, p, [&](const Str& s2, const Str& p2) { if (p2 == p && s2 == pi) allowed = true; });
            if (!allowed) continue;
            const int lb = rid::LowerBound(s, p).lb;
            const auto [lo, hi] = rid::RemRunRange(s, p);
            if (hi - lo < k) continue;
            const double r = double(hi) / lo;
            if (r > best) {
                best = r;
                std::cout << "ratio(hi/lo) " << r << " lb=" << lb << " lo=" << lo << " alg3-worst " << hi << " h(pi)=" << a.hurdles
                          << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
            }
        }
    }
}
