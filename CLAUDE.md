# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

A C++20 library for genome rearrangement analysis, plus a Lean 4 project (`formal/`) that
verifies claims of the papers in `docs/`. Implemented so far:

- Labarre (2018) ApproximateSBPBI (Sorting by Prefix Block Interchanges, 2-approximation)
- Signed genomes with repeated genes and unbalanced content
- Siqueira et al. (2024): adjacency graph, cycle packings, Random Packings (Sect. 3),
  Genetic Algorithm (Sect. 4), indel-potential gain `g(H) = |H| − Σλ(C)`, REM_RUN and
  the reversal+indel distance Algorithm 3 (Sect. 5), ortholog relabeling by a packing
- An improved Algorithm 3 (`ImprovedReversalIndelDistance`: REM_RUN choices + insertions
  of up to three merged runs, ranked by rollout, limited discrepancy search, then branch
  and bound with lb and the common-gene reversal distance as bounds); brute-force tools
  and results are in `experiments/` and `docs/sequeira/findings_rid.md`
- Exact signed reversal distance (Hannenhalli–Pevzner) and optimal reversal sequences

The old C implementation was removed (it is in git history); do not reintroduce it.
`docs/cpp_rewrite/` records the C→C++ migration.

## Build / Test

```bash
make            # libgenome.a + CLI ./genome   (Makefile uses -O2)
make test       # tests/genome_cpp_tests.cpp (Siqueira) + tests/core_tests.cpp (rest)
make sanitize   # ASan/UBSan build of the tests
make format     # clang-format (Google-based, 4 spaces, 80 cols)
```

`CMakeLists.txt` builds the same sources; keep its source list in sync with the `Makefile`.

CLI: `./genome sbpbi|exhaustive|generate|benchmark|random-packing|genetic-algorithm|rid ...`
(run without arguments for usage).

Tests use a minimal in-file `Check(...)` framework, not an external library. Randomized
tests use fixed seeds so they are reproducible.

## Architecture

```
genome-lib/
├── include/genome/<module>/*.hpp   # public headers
├── src/<module>/*.cpp              # implementation
├── apps/genome_cli.cpp             # CLI
├── tests/                          # genome_cpp_tests.cpp, core_tests.cpp
├── experiments/                    # brute-force research tools (not built by make)
├── docs/                           # papers, notes, plans (docs/README.md is the index)
├── formal/                         # Lean 4 verification (Lake project)
└── sites/                          # separate visualizer site (own git repo)
```

| Module | Namespace | Role |
|---|---|---|
| `core/` | `genome` | `Gene`, `Genome` (signed, repeats), `Matrix<T>` |
| `permutation/` | `genome` | `Permutation`, `BreakpointGraph` |
| `graph/` | `genome::graph` | directed/undirected graphs, generators, line graph |
| `io/` | `genome::io` | matrix/permutation file I/O |
| `algorithms/` | `genome::algorithms` | `ApproximateSbpbi`, reversal distance (`reversal.hpp`) |
| `sequeira/` | `genome::sequeira` | `AdjacencyGraph`, `CyclePacking`, `RandomPackingGenerator`, `gain.hpp`, `GeneticAlgorithm`, `distance.hpp`, `ReplicaFreeDiagram` |

Design rules for the Siqueira code: typed IDs (`VertexId`, `EdgeId`, `OccurrenceIndex`);
gain functions (`GainFunction`) and `std::mt19937_64` are injected by the caller;
`CyclePacking` invariants are checked by `IsValidPartial`/`IsValidComplete`, and every
operation that adds cycles keeps the packing partial (`TryAddCycle`, `Complete`).

## Code Conventions

- C++20, `-Wall -Wextra -Werror -pedantic-errors`; all warnings are errors.
- RAII / value types (`std::vector`, `std::span`, `std::optional`); no raw owning pointers.
- Errors are reported with exceptions (`std::invalid_argument`, `PackingError`, ...).
- Run `make test` and `make sanitize` after changes.

## Lean Formalization (`formal/`)

`formal/` is a Lean 4 + Mathlib project that verifies claims of the papers in `docs/`.
Libraries: `GenomeLib` (paper-independent: potential method, signed strings with repeats,
partial→complete solution systems, population search/GA), `Miranda2020` (`docs/miranda/`),
`Siqueira2024` (`docs/sequeira/`). New papers go in `formal/<Author><Year>/` and reuse
`GenomeLib`; promote generally useful pieces into `GenomeLib`. See `formal/README.md` for the
claim → theorem tables. When the C++ code implements a paper algorithm, its tests should
check the properties proved in Lean (e.g. GA elitism ⇒ best gain non-decreasing).

```bash
cd formal && lake exe cache get   # first time only
cd formal && lake build           # verify everything
```

- Import only the Mathlib modules you need (not `import Mathlib`): loading all of Mathlib takes minutes on this machine.
- No `sorry` / `native_decide`; keep it that way.
- `formal/.lake/` (~7.5GB) is git-ignored.

## Docs

- `docs/sequeira/handoff_rid.md` — current research task (RID algorithm), environment and next steps
- `docs/sequeira/findings_rid.md` — research results on Algorithm 3 and the improved algorithm

- `docs/README.md` — index of all documents
- `docs/cpp_rewrite/` — C→C++ migration, behavioral spec, reference cases
- `docs/sequeira/`, `docs/miranda/`, `docs/labarre/` — per-paper PDFs, notes, plans
- `docs/archive/` — old experiment code, not built
