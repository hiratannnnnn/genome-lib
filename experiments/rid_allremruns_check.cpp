// AllRemRuns (library, derived orientation rule) == brute-force enumeration.
#include <iostream>
#include <random>
#include "genome/sequeira/distance.hpp"
#include "rid_remrun.hpp"
namespace sq = genome::sequeira;
using rid::Str;
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]);
    std::mt19937_64 rng(std::atoll(argv[2]));
    int mismatch = 0, total = 0, bad_lb = 0;
    for (int t = 0; t < trials; ++t) {
        const int c = 1 + static_cast<int>(rng() % 7), a = static_cast<int>(rng() % 4), b = static_cast<int>(rng() % 4);
        Str s, p;
        for (int x = 1; x <= c; ++x) { s.push_back(x); p.push_back(x); }
        for (int x = 1; x <= a; ++x) s.push_back(c + x);
        for (int x = 1; x <= b; ++x) p.push_back(c + a + x);
        std::shuffle(s.begin(), s.end(), rng); std::shuffle(p.begin(), p.end(), rng);
        for (int& x : s) if (rng() & 1) x = -x;
        for (int& x : p) if (rng() & 1) x = -x;
        std::set<std::pair<Str, Str>> brute, lib;
        rid::ForEachRemRun(s, p, [&](const Str& s2, const Str& p2) { brute.insert({s2, p2}); });
        const int lb = rid::LowerBound(s, p).lb;
        for (const auto& r : sq::AllRemRuns(genome::Genome::FromSigned(s), genome::Genome::FromSigned(p))) {
            Str s2 = s, p2 = p;
            Str& into = r.side == genome::sequeira::GenomeSide::kS ? s2 : p2;
            into.insert(into.begin() + static_cast<long>(r.position), r.genes.begin(), r.genes.end());
            if (rid::LowerBound(s2, p2).lb != lb - 1) ++bad_lb;
            lib.insert({s2, p2});
        }
        ++total;
        if (brute != lib) {
            ++mismatch;
            if (mismatch <= 3) {
                std::cout << "mismatch brute " << brute.size() << " lib " << lib.size() << " S=";
                for (int x : s) std::cout << x << ' ';
                std::cout << " P="; for (int x : p) std::cout << x << ' '; std::cout << '\n';
            }
        }
    }
    std::cout << "instances " << total << " set mismatch " << mismatch << " lib insertions not lb-1: " << bad_lb << '\n';
}
