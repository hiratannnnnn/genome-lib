// ImprovedReversalIndelDistance with chosen options and its run time.
// Usage: S P merge_three(0/1) budget [lds(0/1)]
#include <chrono>
#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
using Str = std::vector<int>;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int argc, char** argv) {
    namespace sq = genome::sequeira;
    sq::ImprovedRidOptions o;
    o.merge_three_runs = std::atoi(argv[3]) != 0;
    o.max_search_nodes = std::stoul(argv[4]);
    o.limited_discrepancy = argc > 5 && std::atoi(argv[5]) != 0;
    const auto t0 = std::chrono::steady_clock::now();
    const auto r = sq::ImprovedReversalIndelDistance(genome::Genome::FromSigned(Parse(argv[1])), genome::Genome::FromSigned(Parse(argv[2])), o);
    const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "lds " << o.limited_discrepancy << " three " << o.merge_three_runs << " budget " << o.max_search_nodes << " total " << r.operations.size() << " time " << sec << "s" << std::endl;
}
