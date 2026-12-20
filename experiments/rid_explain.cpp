// Compare, on one instance: lb, the reversal distance of the common genes,
// the library with at most two / three merged runs, and the exact distance
// (InsertionFirst up to `limit`).  Used to take miss A apart
// (findings_rid.md 8.5).  Usage: S P limit
#include <iostream>
#include <sstream>
#include <unordered_set>
#include "genome/sequeira/distance.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
static Str Parse(const std::string& t) {
    std::istringstream in(t);
    Str v;
    int x;
    while (in >> x) v.push_back(x);
    return v;
}
int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: S P limit\n";
        return 1;
    }
    namespace sq = genome::sequeira;
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    const int limit = std::atoi(argv[3]);
    std::unordered_set<int> in_s, in_p;
    for (int x : s) in_s.insert(std::abs(x));
    for (int x : p) in_p.insert(std::abs(x));
    Str cs, cp;
    for (int x : s) if (in_p.count(std::abs(x))) cs.push_back(x);
    for (int x : p) if (in_s.count(std::abs(x))) cp.push_back(x);
    const auto gs = genome::Genome::FromSigned(s), gp = genome::Genome::FromSigned(p);
    sq::ImprovedRidOptions two;
    two.merge_three_runs = false;
    const auto r2 = sq::ImprovedReversalIndelDistance(gs, gp, two);
    const auto r3 = sq::ImprovedReversalIndelDistance(gs, gp);
    const int d = rid::InsertionFirst(s, p, limit);
    std::cout << "lb " << r3.lower_bound << " rev(common) " << rid::ReversalOnly(cs, cp)
              << " alg3 " << sq::ReversalIndelDistance(gs, gp).operations.size()
              << " lib2 " << r2.operations.size() << " lib3 " << r3.operations.size()
              << " exact " << (d > limit ? -1 : d) << std::endl;
}
