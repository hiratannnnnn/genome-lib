// Fortress common part (3 super hurdles) + random exclusive genes; exact value
// from the insertion-first normal form.
#include <iostream>
#include <random>
#include "genome/sequeira/distance.hpp"
#include "rid_lib_options.hpp"
#include "rid_moves.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]), extras = std::atoi(argv[2]), copies = std::atoi(argv[3]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    const Str g{1, 3, 4, 6, 5, 7, 2, 8};
    Str base{1};
    for (int i = 0; i < copies; ++i) for (std::size_t j = 1; j < g.size(); ++j) base.push_back(g[j] + 7 * i);
    const int n = static_cast<int>(base.size());
    int miss = 0, alg3miss = 0;
    for (int t = 0; t < trials; ++t) {
        Str s = base, p;
        for (int x = 1; x <= n; ++x) p.push_back(x);
        int label = n + 1;
        for (int e = 0; e < extras; ++e) {
            Str& v = (rng() & 1) ? s : p;
            v.insert(v.begin() + static_cast<long>(rng() % (v.size() + 1)), (rng() & 1 ? 1 : -1) * label++);
        }
        const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
        const auto lib = genome::sequeira::ImprovedReversalIndelDistance(gs, gp, rid::LibOptions());
        const auto a3 = genome::sequeira::ReversalIndelDistance(gs, gp);
        const int exact = rid::InsertionFirst(s, p, static_cast<int>(lib.operations.size()));
        const int got = static_cast<int>(lib.operations.size());
        miss += got != exact; alg3miss += static_cast<int>(a3.operations.size()) != exact;
        std::cout << "lb " << lib.lower_bound << " exact " << exact << " improved " << got << " alg3 " << a3.operations.size()
                  << (got != exact ? "  MISS" : "") << std::endl;
        if (got != exact) { std::cout << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl; }
    }
    std::cout << "trials " << trials << " improved!=exact " << miss << " alg3!=exact " << alg3miss << '\n';
}
