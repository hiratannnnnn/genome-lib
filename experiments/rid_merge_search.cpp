// Search for instances where longer run concatenations beat the library:
// the greedy over move set `mode` (rid_moves.hpp; 5 = up to four runs, any
// position, value 1 + default Algorithm 3) is compared with
// ImprovedReversalIndelDistance (options from rid_lib_options.hpp).  A
// shorter greedy result proves the library is not optimal there, without
// any exact search.  Usage: gen trials n k seed mode
#include <iostream>
#include <random>
#include "genome/sequeira/distance.hpp"
#include "rid_gen.hpp"
#include "rid_lib_options.hpp"
#include "rid_moves.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int gen = std::atoi(argv[1]), trials = std::atoi(argv[2]), n = std::atoi(argv[3]), k = std::atoi(argv[4]);
    std::mt19937_64 rng(std::atoll(argv[5]));
    const int mode = std::atoi(argv[6]);
    int better = 0, worse = 0, certified = 0;
    for (int t = 0; t < trials; ++t) {
        auto [s, p] = rid::Generate(gen, n, k, rng);
        const auto r = genome::sequeira::ImprovedReversalIndelDistance(
            genome::Genome::FromSigned(s), genome::Genome::FromSigned(p), rid::LibOptions());
        const int lib = static_cast<int>(r.operations.size());
        if (r.certified_optimal) { ++certified; continue; }
        const int g = rid::GreedyMoves(s, p, mode, [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); });
        if (g < lib) {
            ++better;
            std::cout << "BETTER greedy " << g << " lib " << lib << " lb " << r.lower_bound << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
        }
        worse += g > lib;
    }
    std::cout << "gen " << gen << " n " << n << " k " << k << " trials " << trials << " mode " << mode << " [" << rid::LibOptionsName()
              << "] certified " << certified << " greedy<lib " << better << " greedy>lib " << worse << std::endl;
}
