CXX      ?= c++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude
SANFLAGS  = -fsanitize=address,undefined -fno-omit-frame-pointer \
            -DGENOME_CHECK_PACKING_STEPS
AR       ?= ar
ARFLAGS   = rcs

SOURCES = src/algorithms/reversal.cpp \
	  src/algorithms/sbpbi.cpp \
	  src/core/genome.cpp \
	  src/graph/graph.cpp \
	  src/io/io.cpp \
	  src/permutation/permutation.cpp \
	  src/sequeira/adjacency_graph.cpp \
	  src/sequeira/cycle_packing.cpp \
	  src/sequeira/distance.cpp \
	  src/sequeira/replica_free_diagram.cpp \
	  src/sequeira/gain.cpp \
	  src/sequeira/genetic_algorithm.cpp \
	  src/sequeira/random_packings.cpp
TESTS = genome_cpp_tests genome_core_tests
APP = genome
LIBRARY = libgenome.a
OBJ_DIR = .obj
OBJECTS = $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SOURCES))
DEPENDS = $(OBJECTS:.o=.d)
HEADERS = $(shell find include -name '*.hpp')
ALL_CPP = $(SOURCES) apps/genome_cli.cpp tests/genome_cpp_tests.cpp \
	  tests/core_tests.cpp

all: $(APP) $(LIBRARY)

$(LIBRARY): $(OBJECTS)
	$(AR) $(ARFLAGS) $@ $^

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -MMD -MP -MF $(@:.o=.d) -c $< -o $@

-include $(DEPENDS)

$(APP): $(LIBRARY) apps/genome_cli.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) apps/genome_cli.cpp -L. -lgenome -o $@

genome_cpp_tests: $(LIBRARY) tests/genome_cpp_tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/genome_cpp_tests.cpp -L. -lgenome -o $@

genome_core_tests: $(LIBRARY) tests/core_tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/core_tests.cpp -L. -lgenome -o $@

test: $(TESTS)
	./genome_cpp_tests
	./genome_core_tests

sanitize: clean
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $(SOURCES) \
		tests/genome_cpp_tests.cpp -o genome_cpp_tests
	$(CXX) $(CXXFLAGS) $(SANFLAGS) $(SOURCES) \
		tests/core_tests.cpp -o genome_core_tests
	ASAN_OPTIONS=detect_leaks=1 ./genome_cpp_tests
	ASAN_OPTIONS=detect_leaks=1 ./genome_core_tests

format:
	clang-format --style=file -i $(ALL_CPP) $(HEADERS)

format-check:
	clang-format --style=file --dry-run --Werror $(ALL_CPP) $(HEADERS)

lint:
	clang-tidy --config-file=../.clang-tidy $(ALL_CPP) -- $(CXXFLAGS)

clean:
	rm -rf $(OBJ_DIR)
	rm -f $(APP) $(LIBRARY) $(TESTS)

.PHONY: all test sanitize format format-check lint clean

