#ifndef GENOME_CORE_MATRIX_HPP
#define GENOME_CORE_MATRIX_HPP

#include <algorithm>
#include <cstddef>
#include <functional>
#include <random>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace genome {

template <typename Value>
class Matrix {
public:
    Matrix() = default;

    Matrix(std::size_t rows,
           std::size_t columns,
           const Value& initial = Value{})
        : rows_(rows), columns_(columns), values_(rows * columns, initial) {}

    static Matrix Identity(std::size_t size) {
        Matrix result(size, size);
        for (std::size_t index = 0; index < size; ++index) {
            result(index, index) = Value{1};
        }
        return result;
    }

    [[nodiscard]] std::size_t Rows() const noexcept {
        return rows_;
    }
    [[nodiscard]] std::size_t Columns() const noexcept {
        return columns_;
    }
    [[nodiscard]] bool Empty() const noexcept {
        return values_.empty();
    }

    Value& operator()(std::size_t row, std::size_t column) {
        CheckPosition(row, column);
        return values_[row * columns_ + column];
    }

    const Value& operator()(std::size_t row, std::size_t column) const {
        CheckPosition(row, column);
        return values_[row * columns_ + column];
    }

    [[nodiscard]] std::span<Value> Row(std::size_t row) {
        if (row >= rows_) {
            throw std::out_of_range("matrix row out of range");
        }
        return {values_.data() + row * columns_, columns_};
    }

    [[nodiscard]] std::span<const Value> Row(std::size_t row) const {
        if (row >= rows_) {
            throw std::out_of_range("matrix row out of range");
        }
        return {values_.data() + row * columns_, columns_};
    }

    [[nodiscard]] std::span<const Value> Values() const noexcept {
        return values_;
    }

    void SwapVertices(std::size_t first, std::size_t second) {
        RequireSquare();
        if (first >= rows_ || second >= rows_) {
            throw std::out_of_range("vertex index out of range");
        }
        for (std::size_t index = 0; index < rows_; ++index) {
            std::swap((*this)(first, index), (*this)(second, index));
        }
        for (std::size_t index = 0; index < rows_; ++index) {
            std::swap((*this)(index, first), (*this)(index, second));
        }
    }

    template <typename Engine>
    void ShuffleVertices(Engine& engine) {
        RequireSquare();
        for (std::size_t index = 0; index + 1 < rows_; ++index) {
            std::uniform_int_distribution<std::size_t> choose(index, rows_ - 1);
            SwapVertices(index, choose(engine));
        }
    }

    friend bool operator==(const Matrix&, const Matrix&) = default;

private:
    void CheckPosition(std::size_t row, std::size_t column) const {
        if (row >= rows_ || column >= columns_) {
            throw std::out_of_range("matrix position out of range");
        }
    }

    void RequireSquare() const {
        if (rows_ != columns_) {
            throw std::invalid_argument("operation requires a square matrix");
        }
    }

    std::size_t rows_{};
    std::size_t columns_{};
    std::vector<Value> values_;
};

template <typename Value>
Matrix<Value> Multiply(const Matrix<Value>& left, const Matrix<Value>& right) {
    if (left.Columns() != right.Rows()) {
        throw std::invalid_argument("incompatible matrix dimensions");
    }
    Matrix<Value> result(left.Rows(), right.Columns());
    for (std::size_t row = 0; row < left.Rows(); ++row) {
        for (std::size_t column = 0; column < right.Columns(); ++column) {
            for (std::size_t inner = 0; inner < left.Columns(); ++inner) {
                result(row, column) += left(row, inner) * right(inner, column);
            }
        }
    }
    return result;
}

template <typename Value>
Value Sum(const Matrix<Value>& matrix) {
    Value result{};
    for (const Value& value : matrix.Values()) {
        result += value;
    }
    return result;
}

template <typename Value>
bool IsSymmetric(const Matrix<Value>& matrix) {
    if (matrix.Rows() != matrix.Columns()) {
        return false;
    }
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        for (std::size_t column = row + 1; column < matrix.Columns();
             ++column) {
            if (matrix(row, column) != matrix(column, row)) {
                return false;
            }
        }
    }
    return true;
}

using IntMatrix = Matrix<int>;
using DoubleMatrix = Matrix<double>;

}  // namespace genome

#endif  // GENOME_CORE_MATRIX_HPP
