// Larger instances (no exact value): evolve the identity by `ops` reversals
// plus ops/4 insertions and ops/4 deletions of single genes (Sect. 6 style),
// with optional segment length cap for reversals.
#include <chrono>
#include <iostream>
#include <random>
#include "genome/sequeira/distance.hpp"
#include "rid_lib_options.hpp"
namespace sq = genome::sequeira;
using Str = std::vector<int>;
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]), n = std::atoi(argv[2]), ops = std::atoi(argv[3]);
    const int cap = std::atoi(argv[4]);
    std::mt19937_64 rng(std::atoll(argv[5]));
    int cert_a3 = 0, cert_imp = 0, better = 0;
    long gap_a3 = 0, gap_imp = 0;
    double t_a3 = 0, t_imp = 0;
    for (int t = 0; t < trials; ++t) {
        Str s(n);
        for (int i = 0; i < n; ++i) s[i] = i + 1;
        Str p = s;
        int label = n + 1;
        for (int o = 0; o < ops; ++o) {
            const int a = static_cast<int>(rng() % p.size());
            const int b = std::min<int>(static_cast<int>(p.size()) - 1, a + static_cast<int>(rng() % cap));
            std::reverse(p.begin() + a, p.begin() + b + 1);
            for (int i = a; i <= b; ++i) p[i] = -p[i];
        }
        for (int o = 0; o < ops / 4; ++o) p.erase(p.begin() + static_cast<long>(rng() % p.size()));
        for (int o = 0; o < ops / 4; ++o)
            p.insert(p.begin() + static_cast<long>(rng() % (p.size() + 1)), (rng() & 1 ? 1 : -1) * label++);
        const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
        auto t0 = std::chrono::steady_clock::now();
        const auto a3 = sq::ReversalIndelDistance(gs, gp);
        auto t1 = std::chrono::steady_clock::now();
        const auto im = sq::ImprovedReversalIndelDistance(gs, gp, rid::LibOptions());
        auto t2 = std::chrono::steady_clock::now();
        t_a3 += std::chrono::duration<double>(t1 - t0).count();
        t_imp += std::chrono::duration<double>(t2 - t1).count();
        cert_a3 += a3.certified_optimal; cert_imp += im.certified_optimal;
        better += im.operations.size() < a3.operations.size();
        gap_a3 += static_cast<long>(a3.operations.size()) - a3.lower_bound;
        gap_imp += static_cast<long>(im.operations.size()) - im.lower_bound;
        if (sq::ApplyOperations(s, im.operations) != p) { std::cout << "INVALID\n"; return 1; }
    }
    std::cout << "[" << rid::LibOptionsName() << "] n=" << n << " ops=" << ops << " cap=" << cap << " trials=" << trials
              << " | alg3: certified " << cert_a3 << " sum(total-lb) " << gap_a3 << " time " << t_a3
              << "s | improved: certified " << cert_imp << " sum(total-lb) " << gap_imp << " time " << t_imp
              << "s | improved<alg3 " << better << '\n';
}
