// Instances built from the three hurdle motifs of miss A (findings_rid.md
// 6.3, 8.5).  On common genes c, c+1, c+2 (then the next motif starts at c+3):
//   type 1:  S: c  s  (c+2) (c+1)      P: c (c+1) (c+2) -p
//   type 2:  S: c (c+2) (c+1)  s       P: c (c+1)  -p  (c+2)
//   type 3:  S: c (c+2) -s  (c+1)      P: c   p  (c+1) (c+2)
// with one S-only gene s and one P-only gene p per motif.  Miss A without its
// gene-free hurdle is "123".  A reversal merges at most two hurdles, while one
// insertion of a block of several p (or s) may touch many motifs at once.
// Prints lb, the library (default options), the greedy over move sets of
// increasing size (rid_moves.hpp, value 1 + default Algorithm 3), and, when
// `exact_limit` > 0, the exact distance by InsertionFirst up to that cost.
// Usage: types exact_limit [max_mode]     e.g. 1231 22 5
#include <chrono>
#include <iostream>
#include "genome/sequeira/distance.hpp"
#include "rid_lib_options.hpp"
#include "rid_moves.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;

static void Print(const Str& v) {
    for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' ';
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: types exact_limit [max_mode]\n";
        return 1;
    }
    const std::string types = argv[1];
    const int k = static_cast<int>(types.size());
    const int exact_limit = std::atoi(argv[2]);
    const int max_mode = argc > 3 ? std::atoi(argv[3]) : k + 1;
    const int common = 3 * k + 1;
    Str s, p;
    int c = 1;
    for (int j = 0; j < k; ++j) {
        const int sj = common + 1 + 2 * j, pj = common + 2 + 2 * j;
        switch (types[static_cast<std::size_t>(j)]) {
            case '1':
                s.insert(s.end(), {c, sj, c + 2, c + 1});
                p.insert(p.end(), {c, c + 1, c + 2, -pj});
                break;
            case '2':
                s.insert(s.end(), {c, c + 2, c + 1, sj});
                p.insert(p.end(), {c, c + 1, -pj, c + 2});
                break;
            case '3':
                s.insert(s.end(), {c, c + 2, -sj, c + 1});
                p.insert(p.end(), {c, pj, c + 1, c + 2});
                break;
            default:
                std::cerr << "motif types are 1, 2, 3\n";
                return 1;
        }
        c += 3;
    }
    s.push_back(c);
    p.push_back(c);
    std::cout << "types " << types << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
    const auto t0 = std::chrono::steady_clock::now();
    auto secs = [&] {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    };
    auto only_common = [&](const Str& v) {
        Str out;
        for (int x : v) if (std::abs(x) <= common) out.push_back(x);
        return out;
    };
    const auto r = genome::sequeira::ImprovedReversalIndelDistance(
        genome::Genome::FromSigned(s), genome::Genome::FromSigned(p), rid::LibOptions());
    std::cout << "lb " << r.lower_bound << " alg3 " << rid::Alg3Total(s, p) << " lib "
              << r.operations.size() << " [" << rid::LibOptionsName() << "] reversal-only(common) "
              << rid::ReversalOnly(only_common(s), only_common(p)) << " t " << secs() << "s" << std::endl;
    for (int mode = 4; mode <= max_mode; ++mode) {
        const int g = rid::GreedyMoves(s, p, mode, [](const Str& a, const Str& b) {
            return rid::Alg3Total(a, b);
        });
        std::cout << "greedy mode " << mode << " (up to " << (mode < 5 ? 3 : mode - 1)
                  << " runs) " << g << " t " << secs() << "s" << std::endl;
    }
    if (exact_limit > 0) {
        const int d = rid::InsertionFirst(s, p, exact_limit);
        std::cout << "exact " << (d > exact_limit ? -1 : d) << " (limit " << exact_limit
                  << ") t " << secs() << "s" << std::endl;
    }
}
