#ifndef GENOME_CORE_GENOME_HPP
#define GENOME_CORE_GENOME_HPP

#include <cstdint>
#include <iosfwd>
#include <span>
#include <string_view>
#include <vector>

namespace genome {

enum class Orientation : std::int8_t { kReverse = -1, kForward = 1 };

struct Gene {
    int label;
    Orientation orientation;

    friend bool operator==(const Gene&, const Gene&) = default;
};

class Genome {
public:
    Genome() = default;
    explicit Genome(std::vector<Gene> genes);

    static Genome Parse(std::string_view text);
    static Genome FromSigned(std::span<const int> values);

    [[nodiscard]] std::span<const Gene> Genes() const noexcept {
        return genes_;
    }
    [[nodiscard]] std::size_t Size() const noexcept {
        return genes_.size();
    }
    [[nodiscard]] std::size_t CountLabel(int label) const;
    [[nodiscard]] int SignedGene(std::size_t position) const;

private:
    std::vector<Gene> genes_;
};

std::ostream& operator<<(std::ostream& stream, const Genome& genome);

}  // namespace genome

#endif
