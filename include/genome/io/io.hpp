#ifndef GENOME_IO_IO_HPP
#define GENOME_IO_IO_HPP

#include <filesystem>

#include "genome/core/matrix.hpp"
#include "genome/permutation/permutation.hpp"

namespace genome::io {

[[nodiscard]] IntMatrix ReadAdjacencyMatrix(const std::filesystem::path& path);
[[nodiscard]] IntMatrix ReadIntMatrix(const std::filesystem::path& path);
[[nodiscard]] DoubleMatrix ReadDoubleMatrix(const std::filesystem::path& path);
[[nodiscard]] IntMatrix ReadAdjacencyList(const std::filesystem::path& path);

void WriteAdjacencyMatrix(const IntMatrix& matrix,
                          const std::filesystem::path& path);
void WriteIntMatrix(const IntMatrix& matrix, const std::filesystem::path& path);
void WriteDoubleMatrix(const DoubleMatrix& matrix,
                       const std::filesystem::path& path);
void WriteAdjacencyList(const IntMatrix& matrix,
                        const std::filesystem::path& path);
void WritePermutation(const Permutation& permutation,
                      const std::filesystem::path& path);

}  // namespace genome::io

#endif  // GENOME_IO_IO_HPP
