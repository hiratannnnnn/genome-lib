// Reproduce Siqueira et al. (2024) Sect. 6.1 (RID group): S has 200 genes
// drawn uniformly from an alphabet of size `sigma` with random signs; T is S
// after O random reversals, then floor(O/4) single-gene deletions and
// floor(O/4) single-gene insertions.  (The label of an inserted gene is not
// stated in the paper; here it is a uniform character of the alphabet with a
// random sign.)  Orthologs are assigned by the GA (r=1000, p=100, m=0.2), then
// the paper's Algorithm 3 and ImprovedReversalIndelDistance are compared
// with the lower bound.  Usage: O sigma pairs seed
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include "genome/core/genome.hpp"
#include "genome/sequeira/adjacency_graph.hpp"
#include "genome/sequeira/distance.hpp"
#include "genome/sequeira/genetic_algorithm.hpp"
#include "rid_lib_options.hpp"
namespace sq = genome::sequeira;
using Clock = std::chrono::steady_clock;
double Since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }
int main(int, char** argv) {
    const int ops = std::atoi(argv[1]), sigma = std::atoi(argv[2]), pairs = std::atoi(argv[3]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    auto gene = [&] { return static_cast<int>(1 + rng() % static_cast<unsigned>(sigma)) * (rng() & 1 ? 1 : -1); };
    double sum_a3 = 0, sum_imp = 0, sum_lb = 0, t_ga = 0, t_a3 = 0, t_imp = 0;
    int better = 0, cert_a3 = 0, cert_imp = 0;
    for (int t = 0; t < pairs; ++t) {
        std::vector<int> s(200);
        for (int& x : s) x = gene();
        std::vector<int> p = s;
        for (int o = 0; o < ops; ++o) {
            std::size_t a = rng() % p.size(), b = rng() % p.size();
            if (a > b) std::swap(a, b);
            std::reverse(p.begin() + static_cast<long>(a), p.begin() + static_cast<long>(b) + 1);
            for (std::size_t i = a; i <= b; ++i) p[i] = -p[i];
        }
        for (int o = 0; o < ops / 4; ++o) p.erase(p.begin() + static_cast<long>(rng() % p.size()));
        for (int o = 0; o < ops / 4; ++o) p.insert(p.begin() + static_cast<long>(rng() % (p.size() + 1)), gene());
        const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
        std::cerr << "pair " << t << " generated" << std::endl;
        auto t0 = Clock::now();
        const auto graph = sq::AdjacencyGraph::Build(gs, gp);
        const auto ga = sq::GeneticAlgorithm(graph, rng).Run();
        const auto pair = sq::RelabelByPacking(gs, gp, ga.best);
        const double ga_sec = Since(t0);
        std::cerr << "pair " << t << " ga done " << ga_sec << "s gain " << ga.best_gain << std::endl;
        // RID_SECT6_DUMP=file: append each relabeled pair as "S | P".
        if (const char* path = std::getenv("RID_SECT6_DUMP")) {
            std::ofstream dump(path, std::ios::app);
            dump << "pair " << t << " | " << pair.s << " | " << pair.p << '\n';
        }
        // RID_SECT6_SKIP_IMPROVED=1: only the GA and Algorithm 3.
        const bool skip_improved = std::getenv("RID_SECT6_SKIP_IMPROVED") != nullptr;
        t0 = Clock::now();
        const auto a3 = sq::ReversalIndelDistance(pair.s, pair.p);
        const double a3_sec = Since(t0);
        std::cerr << "pair " << t << " alg3 " << a3.operations.size() << " lb " << a3.lower_bound << std::endl;
        t0 = Clock::now();
        const auto imp = skip_improved ? a3 : sq::ImprovedReversalIndelDistance(pair.s, pair.p, rid::LibOptions());
        const double imp_sec = Since(t0);
        std::cout << "pair " << t << " gain " << ga.best_gain << " lb " << imp.lower_bound << " alg3 " << a3.operations.size()
                  << " improved " << imp.operations.size() << " ga " << ga_sec << "s alg3 " << a3_sec << "s improved " << imp_sec << "s" << std::endl;
        sum_a3 += static_cast<double>(a3.operations.size()); sum_imp += static_cast<double>(imp.operations.size()); sum_lb += imp.lower_bound;
        t_ga += ga_sec; t_a3 += a3_sec; t_imp += imp_sec;
        better += imp.operations.size() < a3.operations.size();
        cert_a3 += a3.certified_optimal; cert_imp += imp.certified_optimal;
    }
    std::cout << std::fixed << std::setprecision(2) << "SUMMARY O " << ops << " sigma " << sigma << " pairs " << pairs << " [" << rid::LibOptionsName()
              << "] avg alg3 " << sum_a3 / pairs << " improved " << sum_imp / pairs << " lb " << sum_lb / pairs
              << " | improved<alg3 " << better << " certified alg3 " << cert_a3 << " improved " << cert_imp
              << " | avg time ga " << t_ga / pairs << "s alg3 " << t_a3 / pairs << "s improved " << t_imp / pairs << "s" << std::endl;
}
