#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
using Str = std::vector<int>;
int main(int argc, char** argv) {
    const auto s = genome::Genome::Parse(argv[1]), p = genome::Genome::Parse(argv[2]);
    for (int i = 3; i < argc; ++i) {
        genome::sequeira::ImprovedRidOptions o; o.max_search_nodes = std::stoul(argv[i]);
        std::cout << "budget " << o.max_search_nodes << " total "
                  << genome::sequeira::ImprovedReversalIndelDistance(s, p, o).operations.size() << std::endl;
    }
}
