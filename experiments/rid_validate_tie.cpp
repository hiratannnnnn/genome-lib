// Validate the greedy (move set: REM_RUN + run blocks anywhere + pairs of
// run blocks; value: 1 + default Algorithm 3) against the exact distance.
// gen 0: evolve identity by random reversals and block indels.
// gen 1: framed reversed blocks (hurdles) + scattered exclusive genes.
// gen 2: random signed permutation + clustered exclusive blocks.
#include <iostream>
#include <random>
#include "rid_moves.hpp"
#include "genome/sequeira/distance.hpp"
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int gen = std::atoi(argv[1]), trials = std::atoi(argv[2]), n = std::atoi(argv[3]), k = std::atoi(argv[4]);
    std::mt19937_64 rng(std::atoll(argv[5]));
    int libmiss = 0, libvalid = 0; int miss = 0, alg3miss = 0, hist[6] = {};
    for (int t = 0; t < trials; ++t) {
        Str s, p;
        int label = n + 1;
        if (gen == 0) {
            for (int x = 1; x <= n; ++x) s.push_back(x);
            p = s;
            for (int op = 0; op < k; ++op) {
                const int kind = static_cast<int>(rng() % 4);
                if (kind <= 1 && p.size() >= 1) {
                    int a = static_cast<int>(rng() % p.size()), b = static_cast<int>(rng() % p.size());
                    if (a > b) std::swap(a, b);
                    p = rid::Reverse(p, a, b);
                } else if (kind == 2) {  // insertion into p (block of 1-2 new genes)
                    const int len = 1 + static_cast<int>(rng() % 2);
                    const long at = static_cast<long>(rng() % (p.size() + 1));
                    Str blk;
                    for (int i = 0; i < len; ++i) blk.push_back((rng() & 1 ? 1 : -1) * label++);
                    p.insert(p.begin() + at, blk.begin(), blk.end());
                } else if (p.size() > 2) {  // deletion of 1-2 genes from p (they stay in s)
                    const int len = 1 + static_cast<int>(rng() % 2);
                    const long at = static_cast<long>(rng() % (p.size() - len + 1));
                    p.erase(p.begin() + at, p.begin() + at + len);
                }
            }
            // relabel genes deleted from p (still in s) and keep content sane
        } else if (gen == 1) {
            int lab = 1;
            const int blocks = n;
            for (int b = 0; b < blocks; ++b) {
                const int len = 2 + static_cast<int>(rng() % 2);
                s.push_back(lab); p.push_back(lab); ++lab;
                Str blk;
                for (int i = 0; i < len; ++i) { p.push_back(lab + i); blk.push_back(lab + len - 1 - i); }
                if (rng() % 3 == 0) std::shuffle(blk.begin(), blk.end(), rng);
                s.insert(s.end(), blk.begin(), blk.end());
                lab += len;
            }
            s.push_back(lab); p.push_back(lab); ++lab;
            label = lab;
            for (int e = 0; e < k; ++e) {
                Str& v = (rng() & 1) ? s : p;
                v.insert(v.begin() + static_cast<long>(rng() % (v.size() + 1)), (rng() & 1 ? 1 : -1) * label++);
            }
        } else {
            for (int x = 1; x <= n; ++x) { s.push_back(x); p.push_back(x); }
            std::shuffle(s.begin(), s.end(), rng);
            for (int& x : s) if (rng() % 4 == 0) x = -x;
            for (int e = 0; e < k; ++e) {
                Str& v = (rng() & 1) ? s : p;
                const int len = 1 + static_cast<int>(rng() % 3);
                const long at = static_cast<long>(rng() % (v.size() + 1));
                Str blk;
                for (int i = 0; i < len; ++i) blk.push_back((rng() & 1 ? 1 : -1) * label++);
                v.insert(v.begin() + at, blk.begin(), blk.end());
            }
        }
        const int lb = rid::LowerBound(s, p).lb;
        const int a3 = rid::Alg3Total(s, p);
        const int lib_total = static_cast<int>(genome::sequeira::ImprovedReversalIndelDistance(
            genome::Genome::FromSigned(s), genome::Genome::FromSigned(p)).operations.size());
        const int g = rid::TieBranchingMoves(s, p);
        // Exact value from the insertion-first normal form (Sect. 4).
        int d = lb;
        if (std::min(lib_total, g) > lb) d = rid::InsertionFirst(s, p, std::min(lib_total, g));
        {
            const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
            const auto r = genome::sequeira::ImprovedReversalIndelDistance(gs, gp);
            const int lib = static_cast<int>(r.operations.size());
            if (lib != d) {
                ++libmiss;
                std::cout << "LIBMISS " << lib << " d " << d << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
            }
            if (genome::sequeira::ApplyOperations(s, r.operations) == p) ++libvalid;
        }
        hist[std::min(5, d - lb)]++;
        miss += g != d;
        alg3miss += a3 != d;
        if (g != d) { std::cout << "MISS greedy " << g << " d " << d << " lb " << lb << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl; }
    }
    std::cout << "gen " << gen << " trials " << trials << " greedy!=d " << miss << " alg3!=d " << alg3miss << " lib!=d " << libmiss << " lib-valid " << libvalid << " d-lb:";
    for (int h : hist) std::cout << ' ' << h;
    std::cout << std::endl;
}
