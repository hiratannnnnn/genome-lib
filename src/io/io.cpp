#include "genome/io/io.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace genome::io {

namespace {

std::ifstream OpenInput(const std::filesystem::path& path) {
    std::ifstream stream(path);
    if (!stream) {
        throw std::runtime_error("cannot open input file: " + path.string());
    }
    return stream;
}

std::ofstream OpenOutput(const std::filesystem::path& path) {
    std::ofstream stream(path);
    if (!stream) {
        throw std::runtime_error("cannot open output file: " + path.string());
    }
    return stream;
}

template <typename Value>
Matrix<Value> ReadRectangular(std::istream& stream) {
    std::size_t rows = 0;
    std::size_t columns = 0;
    if (!(stream >> rows >> columns)) {
        throw std::runtime_error("matrix dimensions are missing");
    }
    Matrix<Value> result(rows, columns);
    for (std::size_t row = 0; row < rows; ++row) {
        for (std::size_t column = 0; column < columns; ++column) {
            if (!(stream >> result(row, column))) {
                throw std::runtime_error("matrix data is truncated or invalid");
            }
        }
    }
    std::string trailing;
    if (stream >> trailing) {
        throw std::runtime_error("matrix file has trailing data");
    }
    return result;
}

template <typename Value>
void WriteRectangular(const Matrix<Value>& matrix,
                      const std::filesystem::path& path) {
    std::ofstream stream = OpenOutput(path);
    stream << matrix.Rows() << ' ' << matrix.Columns() << '\n';
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        for (std::size_t column = 0; column < matrix.Columns(); ++column) {
            if (column != 0) {
                stream << ' ';
            }
            stream << matrix(row, column);
        }
        stream << '\n';
    }
}

}  // namespace

IntMatrix ReadAdjacencyMatrix(const std::filesystem::path& path) {
    std::ifstream stream = OpenInput(path);
    std::size_t size = 0;
    if (!(stream >> size)) {
        throw std::runtime_error("adjacency matrix size is missing");
    }
    IntMatrix result(size, size);
    for (std::size_t row = 0; row < size; ++row) {
        for (std::size_t column = 0; column < size; ++column) {
            if (!(stream >> result(row, column))) {
                throw std::runtime_error(
                    "adjacency matrix data is truncated or invalid");
            }
        }
    }
    std::string trailing;
    if (stream >> trailing) {
        throw std::runtime_error("adjacency matrix has trailing data");
    }
    return result;
}

IntMatrix ReadIntMatrix(const std::filesystem::path& path) {
    std::ifstream stream = OpenInput(path);
    return ReadRectangular<int>(stream);
}

DoubleMatrix ReadDoubleMatrix(const std::filesystem::path& path) {
    std::ifstream stream = OpenInput(path);
    return ReadRectangular<double>(stream);
}

IntMatrix ReadAdjacencyList(const std::filesystem::path& path) {
    std::ifstream stream = OpenInput(path);
    std::size_t size = 0;
    if (!(stream >> size)) {
        throw std::runtime_error("adjacency list size is missing");
    }
    std::string line;
    std::getline(stream, line);
    IntMatrix result(size, size);
    while (std::getline(stream, line)) {
        if (line.empty()) {
            continue;
        }
        const std::size_t colon = line.find(':');
        if (colon == std::string::npos) {
            throw std::runtime_error("adjacency list line has no colon");
        }
        std::size_t vertex = 0;
        std::istringstream vertex_stream(line.substr(0, colon));
        if (!(vertex_stream >> vertex) || vertex >= size) {
            throw std::runtime_error("invalid adjacency list vertex");
        }
        std::istringstream neighbors(line.substr(colon + 1));
        std::size_t neighbor = 0;
        while (neighbors >> neighbor) {
            if (neighbor >= size || neighbor == vertex) {
                throw std::runtime_error("invalid adjacency list neighbor");
            }
            result(vertex, neighbor) = 1;
        }
        if (!neighbors.eof()) {
            throw std::runtime_error("invalid adjacency list token");
        }
    }
    return result;
}

void WriteAdjacencyMatrix(const IntMatrix& matrix,
                          const std::filesystem::path& path) {
    if (matrix.Rows() != matrix.Columns()) {
        throw std::invalid_argument("adjacency matrix must be square");
    }
    std::ofstream stream = OpenOutput(path);
    stream << matrix.Rows() << '\n';
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        for (std::size_t column = 0; column < matrix.Columns(); ++column) {
            stream << matrix(row, column)
                   << (column + 1 == matrix.Columns() ? '\n' : ' ');
        }
    }
}

void WriteIntMatrix(const IntMatrix& matrix,
                    const std::filesystem::path& path) {
    WriteRectangular(matrix, path);
}

void WriteDoubleMatrix(const DoubleMatrix& matrix,
                       const std::filesystem::path& path) {
    std::ofstream stream = OpenOutput(path);
    stream << matrix.Rows() << ' ' << matrix.Columns() << '\n';
    stream << std::setprecision(17);
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        for (std::size_t column = 0; column < matrix.Columns(); ++column) {
            if (column != 0) {
                stream << ' ';
            }
            stream << matrix(row, column);
        }
        stream << '\n';
    }
}

void WriteAdjacencyList(const IntMatrix& matrix,
                        const std::filesystem::path& path) {
    if (matrix.Rows() != matrix.Columns()) {
        throw std::invalid_argument("adjacency matrix must be square");
    }
    std::ofstream stream = OpenOutput(path);
    stream << matrix.Rows() << '\n';
    for (std::size_t row = 0; row < matrix.Rows(); ++row) {
        stream << row << ':';
        bool first = true;
        for (std::size_t column = 0; column < matrix.Columns(); ++column) {
            if (matrix(row, column) == 0) {
                continue;
            }
            stream << (first ? "" : " ") << column;
            first = false;
        }
        stream << '\n';
    }
}

void WritePermutation(const Permutation& permutation,
                      const std::filesystem::path& path) {
    std::ofstream stream = OpenOutput(path);
    const std::vector<int> values = permutation.NaturalValues();
    stream << values.size() << '\n';
    for (std::size_t index = 0; index < values.size(); ++index) {
        stream << values[index] << (index + 1 == values.size() ? '\n' : ' ');
    }
}

}  // namespace genome::io
