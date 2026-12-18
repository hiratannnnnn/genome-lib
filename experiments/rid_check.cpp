// Brute-force check of lb and Algorithm 3 against the exact RID distance.
#include <iostream>
#include <random>

#include "genome/core/genome.hpp"
#include "genome/sequeira/distance.hpp"
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"

namespace sq = genome::sequeira;
using rid::Str;

Str RandomInstance(std::mt19937_64& rng, int common, int s_only, int p_only,
                   Str& p) {
    // labels 1..common shared, then S-only, then P-only
    Str s;
    for (int x = 1; x <= common + s_only; ++x) s.push_back(x);
    for (int x = 1; x <= common; ++x) p.push_back(x);
    for (int x = 1; x <= p_only; ++x) p.push_back(common + s_only + x);
    std::shuffle(s.begin(), s.end(), rng);
    std::shuffle(p.begin(), p.end(), rng);
    for (int& x : s) if (rng() & 1) x = -x;
    for (int& x : p) if (rng() & 1) x = -x;
    return s;
}

void Print(const Str& v) {
    for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' ';
}

int main(int argc, char** argv) {
    const int trials = argc > 1 ? std::atoi(argv[1]) : 200;
    const int max_common = argc > 2 ? std::atoi(argv[2]) : 4;
    const int max_extra = argc > 3 ? std::atoi(argv[3]) : 2;
    const bool use_bfs = argc > 4 ? std::atoi(argv[4]) : 1;
    std::mt19937_64 rng(argc > 5 ? std::atoll(argv[5]) : 1);
    int best_gap = 0, roll_gap = 0; int lb_mismatch = 0, lb_violation = 0, alg_gap = 0, ida_mismatch = 0;
    double worst = 0;
    int hist[8] = {};
    for (int t = 0; t < trials; ++t) {
        const int c = 1 + static_cast<int>(rng() % max_common);
        const int a = static_cast<int>(rng() % (max_extra + 1));
        const int b = static_cast<int>(rng() % (max_extra + 1));
        Str p;
        Str s = RandomInstance(rng, c, a, b, p);
        const auto gs = genome::Genome::FromSigned(s);
        const auto gp = genome::Genome::FromSigned(p);
        const int lb_lib = sq::RidLowerBound(gs, gp);
        const auto parts = rid::LowerBound(s, p);
        if (lb_lib != parts.lb) ++lb_mismatch;
        const int exact = use_bfs ? rid::BfsDistance(s, p) : rid::IdaDistance(s, p);
        if (use_bfs && exact >= 0) {
            if (rid::IdaDistance(s, p) != exact) ++ida_mismatch;
        }
        const sq::RidResult alg = sq::ReversalIndelDistance(gs, gp);
        const int total = static_cast<int>(alg.operations.size());
        if (exact >= 0 && parts.lb > exact) {
            ++lb_violation;
            std::cout << "LB VIOLATION lb=" << parts.lb << " d=" << exact << " S=";
            Print(s); std::cout << " P="; Print(p); std::cout << '\n';
        }
        if (exact > 0) {
            const double r = static_cast<double>(total) / exact;
            if (r > worst) {
                worst = r;
                std::cout << "worst ratio " << total << "/" << exact
                          << " lb=" << parts.lb << " S=";
                Print(s); std::cout << " P="; Print(p); std::cout << '\n';
            }
            if (total != exact) ++alg_gap;
            const int best3 = rid::BestAlgorithm3(s, p);
            if (best3 != exact) {
                ++best_gap;
                std::cout << "BEST-ALG3 GAP " << best3 << " vs d=" << exact
                          << " lb=" << parts.lb << " S=";
                Print(s); std::cout << " P="; Print(p); std::cout << '\n';
            }
            const int roll = rid::RolloutAlgorithm3(s, p, [](const Str& a, const Str& b) {
                return static_cast<int>(sq::ReversalIndelDistance(genome::Genome::FromSigned(a), genome::Genome::FromSigned(b)).operations.size());
            });
            if (roll != exact) {
                ++roll_gap;
                std::cout << "ROLLOUT GAP " << roll << " vs d=" << exact << " S=";
                Print(s); std::cout << " P="; Print(p); std::cout << '\n';
            }
            hist[std::min(7, exact - parts.lb)]++;
        }
    }
    std::cout << "trials " << trials << " lb_mismatch " << lb_mismatch
              << " ida_mismatch " << ida_mismatch << " lb_violation "
              << lb_violation << " alg3!=d " << alg_gap << " worst " << worst << " bestalg3!=d " << best_gap << " rollout!=d " << roll_gap
              << "\nd-lb histogram:";
    for (int k = 0; k < 8; ++k) std::cout << ' ' << hist[k];
    std::cout << '\n';
}
