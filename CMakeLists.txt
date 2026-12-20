cmake_minimum_required(VERSION 3.20)
project(genome_cpp LANGUAGES CXX)

option(GENOME_ENABLE_SANITIZERS "Enable address and undefined sanitizers" OFF)

add_library(genome_cpp
    src/algorithms/reversal.cpp
    src/algorithms/sbpbi.cpp
    src/core/genome.cpp
    src/graph/graph.cpp
    src/io/io.cpp
    src/permutation/permutation.cpp
    src/sequeira/adjacency_graph.cpp
    src/sequeira/cycle_packing.cpp
    src/sequeira/distance.cpp
    src/sequeira/replica_free_diagram.cpp
    src/sequeira/gain.cpp
    src/sequeira/genetic_algorithm.cpp
    src/sequeira/random_packings.cpp)
target_include_directories(genome_cpp PUBLIC include)
target_compile_features(genome_cpp PUBLIC cxx_std_20)
target_compile_options(genome_cpp PRIVATE
    -Wall -Wextra -Werror -pedantic-errors)

if(GENOME_ENABLE_SANITIZERS)
    target_compile_options(genome_cpp PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_definitions(genome_cpp PUBLIC GENOME_CHECK_PACKING_STEPS)
    target_link_options(genome_cpp PUBLIC -fsanitize=address,undefined)
endif()

add_executable(genome_cpp_tests tests/genome_cpp_tests.cpp)
target_link_libraries(genome_cpp_tests PRIVATE genome_cpp)
target_compile_options(genome_cpp_tests PRIVATE
    -Wall -Wextra -Werror -pedantic-errors)

add_executable(genome_core_tests tests/core_tests.cpp)
target_link_libraries(genome_core_tests PRIVATE genome_cpp)
target_compile_options(genome_core_tests PRIVATE
    -Wall -Wextra -Werror -pedantic-errors)

add_executable(genome apps/genome_cli.cpp)
target_link_libraries(genome PRIVATE genome_cpp)
target_compile_options(genome PRIVATE
    -Wall -Wextra -Werror -pedantic-errors)

enable_testing()
add_test(NAME genome_cpp_tests COMMAND genome_cpp_tests)
add_test(NAME genome_core_tests COMMAND genome_core_tests)

