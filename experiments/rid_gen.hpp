// Random instance families of rid_validate (shared by the search tools).
// gen 0: evolve identity by random reversals and block indels.
// gen 1: framed reversed blocks (hurdles) + scattered exclusive genes.
// gen 2: random signed permutation + clustered exclusive blocks.
#ifndef RID_GEN_HPP
#define RID_GEN_HPP
#include <algorithm>
#include <random>
#include <utility>
#include <vector>
#include "rid_exact.hpp"  // Reverse
namespace rid {
inline std::pair<std::vector<int>, std::vector<int>> Generate(int gen, int n, int k, std::mt19937_64& rng) {
    using Str = std::vector<int>;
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
    return {s, p};
}
}  // namespace rid
#endif
