// Instances with several hurdle blocks plus a few exclusive genes.
#include <iostream>
#include <random>

#include "genome/core/genome.hpp"
#include "genome/sequeira/distance.hpp"
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"

namespace sq = genome::sequeira;
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }

int main(int argc, char** argv) {
    const int trials = std::atoi(argv[1]);
    const int blocks = std::atoi(argv[2]);
    const int extras = std::atoi(argv[3]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    double worst_ratio = 0; int hist[8] = {}, alg_gap = 0, roll_gap = 0, best_gap = 0, viol = 0;
    for (int t = 0; t < trials; ++t) {
        // common genes: blocks of the form F (+k ... +1 reversed run) with frames
        Str s, p;
        int label = 1;
        for (int b = 0; b < blocks; ++b) {
            const int len = 2 + static_cast<int>(rng() % 2);  // 2 or 3 genes
            s.push_back(label); p.push_back(label); ++label;
            Str blk;
            for (int i = 0; i < len; ++i) { p.push_back(label + i); blk.push_back(label + len - 1 - i); }
            s.insert(s.end(), blk.begin(), blk.end());
            label += len;
        }
        s.push_back(label); p.push_back(label); ++label;
        // exclusive genes
        for (int e = 0; e < extras; ++e) {
            Str& target = (rng() & 1) ? s : p;
            const int x = (rng() & 1) ? label : -label;
            ++label;
            target.insert(target.begin() + static_cast<long>(rng() % (target.size() + 1)), x);
        }
        const auto parts = rid::LowerBound(s, p);
        const int d = rid::IdaDistance(s, p);
        if (parts.lb > d) ++viol;
        const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
        const int alg = static_cast<int>(sq::ReversalIndelDistance(gs, gp).operations.size());
        const int best = rid::BestAlgorithm3(s, p);
        const int roll = rid::RolloutAlgorithm3(s, p, [](const Str& a, const Str& b) {
            return static_cast<int>(sq::ReversalIndelDistance(genome::Genome::FromSigned(a), genome::Genome::FromSigned(b)).operations.size());
        });
        const int adv = rid::WorstAlgorithm3(s, p);
        if (double(adv) / d > worst_ratio) {
            worst_ratio = double(adv) / d;
            std::cout << "adv " << adv << "/" << d << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
        }
        hist[std::min(7, d - parts.lb)]++;
        alg_gap += alg != d; roll_gap += roll != d; best_gap += best != d;
        if (best != d || roll != d) {
            std::cout << "gap d=" << d << " lb=" << parts.lb << " alg3=" << alg << " best=" << best
                      << " roll=" << roll << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
        }
    }
    std::cout << "trials " << trials << " lb_viol " << viol << " alg3!=d " << alg_gap << " best!=d "
              << best_gap << " roll!=d " << roll_gap << " worst adv ratio " << worst_ratio << "\nd-lb:";
    for (int k : hist) std::cout << ' ' << k;
    std::cout << '\n';
}
