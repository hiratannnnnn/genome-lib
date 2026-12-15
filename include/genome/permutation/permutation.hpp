#ifndef GENOME_PERMUTATION_PERMUTATION_HPP
#define GENOME_PERMUTATION_PERMUTATION_HPP

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace genome {

class Permutation {
public:
    explicit Permutation(std::vector<std::size_t> values);

    static Permutation Identity(std::size_t size);
    static Permutation FromNatural(std::span<const int> values);

    [[nodiscard]] std::size_t Size() const noexcept;
    [[nodiscard]] std::span<const std::size_t> Values() const noexcept;
    [[nodiscard]] std::vector<int> NaturalValues() const;
    [[nodiscard]] bool IsIdentity() const noexcept;
    [[nodiscard]] Permutation Inverse() const;
    [[nodiscard]] Permutation Compose(const Permutation& applied_first) const;
    [[nodiscard]] std::size_t CountBreakpoints() const noexcept;
    [[nodiscard]] std::optional<std::size_t> Find(std::size_t value) const;
    [[nodiscard]] std::optional<std::size_t> FirstBreakpoint() const noexcept;
    bool Advance();

    friend bool operator==(const Permutation&, const Permutation&) = default;

private:
    std::vector<std::size_t> values_;
};

struct BreakpointVertex {
    std::size_t gray_neighbor;
    std::size_t black_neighbor;
    std::size_t cycle;
};

class BreakpointGraph {
public:
    explicit BreakpointGraph(const Permutation& permutation);

    [[nodiscard]] std::span<const BreakpointVertex> Vertices() const noexcept;
    [[nodiscard]] std::size_t CycleCount() const noexcept;

private:
    std::vector<BreakpointVertex> vertices_;
    std::size_t cycle_count_{};
};

}  // namespace genome

#endif  // GENOME_PERMUTATION_PERMUTATION_HPP
