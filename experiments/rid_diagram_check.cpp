#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include "genome/sequeira/replica_free_diagram.hpp"
namespace sq = genome::sequeira;
using Str = std::vector<int>;
int main(int, char** argv) {
    std::mt19937_64 rng(std::atoll(argv[2]));
    int bad = 0;
    for (int t = 0; t < std::atoi(argv[1]); ++t) {
        const int c = static_cast<int>(rng() % 9), a = static_cast<int>(rng() % 5), b = static_cast<int>(rng() % 5);
        Str s, p;
        for (int x = 1; x <= c; ++x) { s.push_back(x); p.push_back(x); }
        for (int x = 1; x <= a; ++x) s.push_back(c + x);
        for (int x = 1; x <= b; ++x) p.push_back(c + a + x);
        std::shuffle(s.begin(), s.end(), rng); std::shuffle(p.begin(), p.end(), rng);
        for (int& x : s) if (rng() & 1) x = -x;
        for (int& x : p) if (rng() & 1) x = -x;
        const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
        const sq::ReplicaFreeDiagram d(s, p);
        auto key = [](const std::vector<sq::RemRunInsertion>& v) {
            std::set<std::tuple<int, std::size_t, Str>> k;
            for (const auto& r : v) k.insert({static_cast<int>(r.side), r.position, r.genes});
            return k;
        };
        const bool ok = d.LowerBound() == sq::RidLowerBound(gs, gp) && key(d.RemRuns(false)) == key(sq::AllRemRuns(gs, gp));
        if (!ok && ++bad <= 3) {
            std::cout << "mismatch lb " << d.LowerBound() << " vs " << sq::RidLowerBound(gs, gp) << " S=";
            for (int x : s) std::cout << x << ' ';
            std::cout << " P="; for (int x : p) std::cout << x << ' '; std::cout << '\n';
        }
    }
    std::cout << "mismatches " << bad << '\n';
}
