#include "genome/permutation/permutation.hpp"

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace genome {

Permutation::Permutation(std::vector<std::size_t> values)
    : values_(std::move(values)) {
    std::vector<bool> seen(values_.size(), false);
    for (const std::size_t value : values_) {
        if (value >= values_.size() || seen[value]) {
            throw std::invalid_argument(
                "permutation must contain each value in [0, n) once");
        }
        seen[value] = true;
    }
}

Permutation Permutation::Identity(std::size_t size) {
    std::vector<std::size_t> values(size);
    std::iota(values.begin(), values.end(), 0);
    return Permutation(std::move(values));
}

Permutation Permutation::FromNatural(std::span<const int> values) {
    std::vector<std::size_t> converted;
    converted.reserve(values.size());
    for (const int value : values) {
        if (value <= 0) {
            throw std::invalid_argument(
                "natural permutation values must be positive");
        }
        converted.push_back(static_cast<std::size_t>(value - 1));
    }
    return Permutation(std::move(converted));
}

std::size_t Permutation::Size() const noexcept {
    return values_.size();
}

std::span<const std::size_t> Permutation::Values() const noexcept {
    return values_;
}

std::vector<int> Permutation::NaturalValues() const {
    std::vector<int> result;
    result.reserve(values_.size());
    for (const std::size_t value : values_) {
        result.push_back(static_cast<int>(value + 1));
    }
    return result;
}

bool Permutation::IsIdentity() const noexcept {
    for (std::size_t index = 0; index < values_.size(); ++index) {
        if (values_[index] != index) {
            return false;
        }
    }
    return true;
}

Permutation Permutation::Inverse() const {
    std::vector<std::size_t> inverse(values_.size());
    for (std::size_t index = 0; index < values_.size(); ++index) {
        inverse[values_[index]] = index;
    }
    return Permutation(std::move(inverse));
}

Permutation Permutation::Compose(const Permutation& applied_first) const {
    if (Size() != applied_first.Size()) {
        throw std::invalid_argument("permutation sizes differ");
    }
    std::vector<std::size_t> result(Size());
    for (std::size_t index = 0; index < Size(); ++index) {
        result[index] = values_[applied_first.values_[index]];
    }
    return Permutation(std::move(result));
}

std::size_t Permutation::CountBreakpoints() const noexcept {
    if (values_.empty()) {
        return 0;
    }
    std::size_t count = values_.front() != 0 ? 1 : 0;
    for (std::size_t index = 0; index + 1 < values_.size(); ++index) {
        count += values_[index + 1] != values_[index] + 1;
    }
    count += values_.back() + 1 != values_.size();
    return count;
}

std::optional<std::size_t> Permutation::Find(std::size_t value) const {
    const auto found = std::find(values_.begin(), values_.end(), value);
    if (found == values_.end()) {
        return std::nullopt;
    }
    return static_cast<std::size_t>(found - values_.begin());
}

std::optional<std::size_t> Permutation::FirstBreakpoint() const noexcept {
    for (std::size_t index = 0; index + 1 < values_.size(); ++index) {
        if (values_[index + 1] != values_[index] + 1) {
            return index;
        }
    }
    return std::nullopt;
}

bool Permutation::Advance() {
    return std::next_permutation(values_.begin(), values_.end());
}

BreakpointGraph::BreakpointGraph(const Permutation& permutation)
    : vertices_(2 * (permutation.Size() + 1)) {
    for (std::size_t vertex = 0; vertex < vertices_.size(); ++vertex) {
        vertices_[vertex].gray_neighbor =
            vertex % 2 == 0 ? vertex + 1 : vertex - 1;
    }
    const std::vector<int> natural = permutation.NaturalValues();
    std::vector<std::size_t> extended(permutation.Size() + 2);
    extended.front() = 0;
    extended.back() = permutation.Size() + 1;
    for (std::size_t index = 0; index < permutation.Size(); ++index) {
        extended[index + 1] = static_cast<std::size_t>(natural[index]);
    }
    for (std::size_t index = 0; index <= permutation.Size(); ++index) {
        const std::size_t right = 2 * extended[index];
        const std::size_t left = 2 * extended[index + 1] - 1;
        vertices_[right].black_neighbor = left;
        vertices_[left].black_neighbor = right;
    }
    std::vector<bool> visited(vertices_.size(), false);
    for (std::size_t start = 0; start < vertices_.size(); ++start) {
        if (visited[start]) {
            continue;
        }
        std::size_t current = start;
        while (!visited[current]) {
            visited[current] = true;
            vertices_[current].cycle = cycle_count_;
            current = vertices_[current].black_neighbor;
            visited[current] = true;
            vertices_[current].cycle = cycle_count_;
            current = vertices_[current].gray_neighbor;
        }
        ++cycle_count_;
    }
}

std::span<const BreakpointVertex> BreakpointGraph::Vertices() const noexcept {
    return vertices_;
}

std::size_t BreakpointGraph::CycleCount() const noexcept {
    return cycle_count_;
}

}  // namespace genome
