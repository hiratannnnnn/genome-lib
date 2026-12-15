#include "genome/core/genome.hpp"

#include <charconv>
#include <climits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace genome {

namespace {

Gene MakeGene(int value) {
    if (value == 0 || value == INT_MIN) {
        throw std::invalid_argument("gene must be a non-zero signed integer");
    }
    return Gene{value < 0 ? -value : value,
                value < 0 ? Orientation::kReverse : Orientation::kForward};
}

}  // namespace

Genome::Genome(std::vector<Gene> genes) : genes_(std::move(genes)) {
    for (const Gene& gene : genes_) {
        if (gene.label <= 0 || (gene.orientation != Orientation::kForward &&
                                gene.orientation != Orientation::kReverse)) {
            throw std::invalid_argument("invalid gene");
        }
    }
}

Genome Genome::Parse(std::string_view text) {
    std::vector<Gene> genes;
    std::size_t position = 0;
    while (position < text.size()) {
        while (position < text.size() &&
               (text[position] == ' ' || text[position] == '\t' ||
                text[position] == '\n' || text[position] == '\r' ||
                text[position] == '\f' || text[position] == '\v')) {
            ++position;
        }
        if (position == text.size()) {
            break;
        }
        const std::size_t begin = position;
        while (position < text.size() && text[position] != ' ' &&
               text[position] != '\t' && text[position] != '\n' &&
               text[position] != '\r' && text[position] != '\f' &&
               text[position] != '\v') {
            ++position;
        }
        const std::string_view token = text.substr(begin, position - begin);
        const std::string_view number =
            !token.empty() && token.front() == '+' ? token.substr(1) : token;
        if (number.empty()) {
            throw std::invalid_argument("invalid gene token: " +
                                        std::string(token));
        }
        int value = 0;
        const auto [end, error] = std::from_chars(
            number.data(), number.data() + number.size(), value);
        if (error != std::errc{} || end != number.data() + number.size()) {
            throw std::invalid_argument("invalid gene token: " +
                                        std::string(token));
        }
        genes.push_back(MakeGene(value));
    }
    return Genome(std::move(genes));
}

Genome Genome::FromSigned(std::span<const int> values) {
    std::vector<Gene> genes;
    genes.reserve(values.size());
    for (const int value : values) {
        genes.push_back(MakeGene(value));
    }
    return Genome(std::move(genes));
}

std::size_t Genome::CountLabel(int label) const {
    if (label <= 0) {
        return 0;
    }
    std::size_t count = 0;
    for (const Gene& gene : genes_) {
        count += gene.label == label;
    }
    return count;
}

int Genome::SignedGene(std::size_t position) const {
    const Gene& gene = genes_.at(position);
    return gene.label * static_cast<int>(gene.orientation);
}

std::ostream& operator<<(std::ostream& stream, const Genome& genome) {
    for (std::size_t i = 0; i < genome.Size(); ++i) {
        if (i != 0) {
            stream << ' ';
        }
        const Gene& gene = genome.Genes()[i];
        stream << (gene.orientation == Orientation::kForward ? '+' : '-')
               << gene.label;
    }
    return stream;
}

}  // namespace genome
