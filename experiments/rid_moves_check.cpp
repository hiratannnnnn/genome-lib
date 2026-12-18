// Which move set reaches the exact distance?  Random + hurdle-rich instances.
#include <iostream>
#include <random>
#include "rid_moves.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int trials = std::atoi(argv[1]), blocks = std::atoi(argv[2]), extras = std::atoi(argv[3]);
    std::mt19937_64 rng(std::atoll(argv[4]));
    int miss[4] = {}; int gmiss[4] = {};
    for (int t = 0; t < trials; ++t) {
        Str s, p;
        int label = 1;
        for (int b = 0; b < blocks; ++b) {
            const int len = 2 + static_cast<int>(rng() % 2);
            s.push_back(label); p.push_back(label); ++label;
            Str blk;
            for (int i = 0; i < len; ++i) { p.push_back(label + i); blk.push_back(label + len - 1 - i); }
            if (rng() % 2) std::shuffle(blk.begin(), blk.end(), rng);
            s.insert(s.end(), blk.begin(), blk.end());
            label += len;
        }
        s.push_back(label); p.push_back(label); ++label;
        for (int e = 0; e < extras; ++e) {
            Str& v = (rng() & 1) ? s : p;
            const int x = (rng() & 1) ? label : -label;
            ++label;
            v.insert(v.begin() + static_cast<long>(rng() % (v.size() + 1)), x);
        }
        const int d = rid::IdaDistance(s, p);
        int r[4];
        for (int mode = 1; mode <= 3; ++mode) { r[mode] = rid::OptOverMoves(s, p, mode); miss[mode] += r[mode] != d; }
        for (int mode = 1; mode <= 3; ++mode) {
            const int g = rid::GreedyMoves(s, p, mode, [](const Str& a, const Str& b) { return rid::Alg3Total(a, b); });
            gmiss[mode] += g != d;
            if (mode == 3 && g != d) { std::cout << "greedy3 miss " << g << " vs " << d << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl; }
        }
        if (r[3] != d) { std::cout << "mode3 miss " << r[3] << " vs " << d << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl; }
    }
    std::cout << "trials " << trials << " miss remrun " << miss[1] << " +anywhere " << miss[2] << " +pairs " << miss[3] << "\ngreedy miss remrun " << gmiss[1] << " +anywhere " << gmiss[2] << " +pairs " << gmiss[3] << '\n';
}
