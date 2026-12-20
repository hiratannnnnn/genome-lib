// ImprovedReversalIndelDistance under several search budgets.  Usage: S P
#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
using Str = std::vector<int>;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int, char** argv) {
    namespace sq = genome::sequeira;
    const auto gs = genome::Genome::FromSigned(Parse(argv[1])), gp = genome::Genome::FromSigned(Parse(argv[2]));
    for (std::size_t b : {0UL, 20000UL, 200000UL, 2000000UL}) {
        sq::ImprovedRidOptions o; o.max_search_nodes = b;
        std::cout << "budget " << b << ": " << sq::ImprovedReversalIndelDistance(gs, gp, o).operations.size() << std::endl;
    }
}
