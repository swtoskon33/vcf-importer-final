# VCF Importer

![CI](https://github.com/swtoskon33/vcf-importer-final/actions/workflows/ci.yml/badge.svg)
![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)
![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C.svg)

A multithreaded C++20 application that imports VCF (Variant Call Format) files into a PostgreSQL database using a clean, layered architecture.

## Table of Contents

- [Quick Start](#quick-start)
- [Architecture](#architecture)
- [Dependencies](#dependencies)
- [Build](#build)
- [Environment Variables](#environment-variables)
- [Run](#run)
- [Run Tests](#run-tests)
- [Design Decisions](#design-decisions)
- [Exit Codes](#exit-codes)
- [Known Limitations](#known-limitations)

---

## Quick Start

```bash
# Start PostgreSQL in Docker
docker run -d --name vcf-db \
    -e POSTGRES_PASSWORD=secret \
    -e POSTGRES_DB=variants \
    -p 5432:5432 postgres:15

# Set environment variables
export VCF_DB_HOST=localhost
export VCF_DB_PORT=5432
export VCF_DB_NAME=variants
export VCF_DB_USER=postgres
export VCF_DB_PASSWORD=secret

# Build
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel

# Run on the included sample VCF (200 variants)
./vcf_importer --vcf ../data/sample.vcf --threads 4

# Verify sorting
docker exec -it vcf-db psql -U postgres -d variants -c \
    "SELECT chromosome, position, ref, alt FROM variants ORDER BY chromosome, position LIMIT 20;"
```

A sample VCF with 200 variants is included in `data/sample.vcf` so you can try the importer immediately.

### Shortcut script

```bash
./scripts/run.sh data/sample.vcf 4
```

Starts the Postgres container if needed, sets the environment variables, and runs the importer.

---

## Architecture

```
                   ┌─────────────────┐
                   │      app        │  CLI args, env config,
                   │   (main.cpp)    │  composition root
                   └────────┬────────┘
                            │
                   ┌────────▼────────┐
                   │    pipeline     │  Producer/consumer,
                   │   (threading)   │  bounded queues
                   └────────┬────────┘
                            │
            ┌───────────────┼───────────────┐
            │               │               │
   ┌────────▼────────┐ ┌────▼─────┐  ┌─────▼─────┐
   │     parsing     │ │   dal    │  │   core    │
   │  (VCF + JSON)   │ │(Postgres)│  │ (errors,  │
   │                 │ │          │  │  logging) │
   └────────┬────────┘ └─────┬────┘  └───────────┘
            │                │
            └───────┬────────┘
                    │
           ┌────────▼────────┐
           │     domain      │  Variant, Chromosome
           │   (entities)    │  Zero dependencies
           └─────────────────┘
```

Dependencies flow downward. The component boundaries are enforced by CMake — if a file in `parsing/` accidentally `#include`s something from `dal/`, the build breaks.

| Component    | Folder         | Responsibility                                           |
|---|---|---|
| Domain Model | `src/domain/`  | Variant entity, Chromosome value object                  |
| VCF Parsing  | `src/parsing/` | Header parsing, line parsing, JSON serialization         |
| Pipeline     | `src/pipeline/`| Multithreaded producer/consumer orchestration            |
| DAL          | `src/dal/`     | IVariantRepository interface + PostgreSQL implementation |
| Application  | `src/app/`     | CLI entry point, env config, composition root            |
| Core         | `src/core/`    | Cross-cutting: typed exceptions, logger                  |

All database access goes through the `IVariantRepository` interface. No component outside `dal/` contains SQL.

---

## Dependencies

| Library        | Purpose                  |
|---|---|
| libpqxx        | PostgreSQL C++ client    |
| nlohmann/json  | JSON serialization       |
| spdlog         | Thread-safe logging      |
| GoogleTest     | Unit testing             |

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install -y \
    build-essential cmake pkg-config \
    libpqxx-dev nlohmann-json3-dev libspdlog-dev libgtest-dev
```

> **Note:** some Ubuntu versions ship a `libpqxx-dev` package built against an older C++ ABI that can cause `std::source_location` linker errors. If you hit that, build libpqxx 7.9+ from source — the CI workflow in `.github/workflows/ci.yml` shows the exact commands.

### macOS

```bash
brew install cmake libpqxx nlohmann-json spdlog googletest
```

---

## Build

```bash
git clone https://github.com/swtoskon33/vcf-importer-final.git
cd vcf-importer-final

mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
```

For development with sanitizers enabled:

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --parallel
```

Debug builds enable AddressSanitizer and UndefinedBehaviorSanitizer.

---

## Environment Variables

Database connection details are read from environment variables. The application exits with a clear error if any are missing.

| Variable          | Description        | Example     |
|---|---|---|
| `VCF_DB_HOST`     | PostgreSQL host    | `localhost` |
| `VCF_DB_PORT`     | PostgreSQL port    | `5432`      |
| `VCF_DB_NAME`     | Database name      | `variants`  |
| `VCF_DB_USER`     | Database user      | `postgres`  |
| `VCF_DB_PASSWORD` | Database password  | `secret`    |

```bash
export VCF_DB_HOST=localhost
export VCF_DB_PORT=5432
export VCF_DB_NAME=variants
export VCF_DB_USER=postgres
export VCF_DB_PASSWORD=secret
```

---

## Run

```bash
# Basic usage
./vcf_importer --vcf input.vcf

# With explicit thread count
./vcf_importer --vcf input.vcf --threads 4

# Help
./vcf_importer --help
```

The importer parses the VCF header, reads and parses the data lines using N parser threads, sorts the variants by (chromosome, position), and inserts them in a single transaction. Progress is logged to stderr.

---

## Run Tests

```bash
cd build
ctest --output-on-failure
```

To run a specific test suite:

```bash
./test_chromosome
./test_vcf_line_parser
./test_json_serializer
./test_bounded_queue
./test_pipeline
```

The tests use an in-memory mock repository, so a running PostgreSQL instance is not required.

---

## Design Decisions

**Threading model.** One reader thread streams batches of lines into a bounded queue. N parser workers consume those batches and push parsed `Variant` objects into a second bounded queue. One writer thread collects the variants, sorts them, and inserts them. The bounded queues provide natural backpressure — if the parsers fall behind, the reader blocks instead of filling memory.

**Why one reader.** VCF lines have variable length, so splitting the file into parallel chunks would require careful boundary handling and copying the header schema to every chunk. Sequential reading is fast enough thanks to OS readahead; the real bottleneck is parsing, which is what we parallelize.

**Why one writer.** The assignment allows single-threaded DB access. One writer with one connection avoids index contention and removes any risk of deadlocks.

**Sorting.** Variants are sorted in memory by (chromosome, position) before the bulk insert. A composite index on the same columns ensures the `ORDER BY chromosome, position` query returns sorted results regardless of physical row order.

**Chromosome as integer.** The chromosome name (`chr1`, `chrX`) is converted to an integer so sorting is numeric. Lexicographic sorting would place `chr10` before `chr2`. Mapping: `chr1–chr22` → 1–22, `chrX` → 23, `chrY` → 24, `chrM/chrMT` → 25.

**Single transaction.** The entire import runs inside one transaction. If anything fails, the transaction rolls back and the database is left clean. No half-imports.

**JSONB column.** PostgreSQL's JSONB stores data in binary form and supports indexing and `->` / `->>` operators. Plain TEXT or JSON would lose that.

**Type inference.** Field types for INFO and FORMAT are read from the `##INFO` and `##FORMAT` header lines and shared with all parser workers as an immutable `shared_ptr<const VcfHeaderSchema>`. Multi-value fields are stored as comma-joined strings, which the spec explicitly allows.

**Error handling.** Errors propagate as typed exceptions (`ParseError`, `DalError`, `ConfigError`, `PipelineError`). Exceptions thrown inside worker threads are captured with `std::exception_ptr` and rethrown on the main thread. Malformed VCF lines are skipped with a warning rather than aborting the import.

**Parser extensibility.** The parser is currently VCF-specific rather than behind an `IVariantParser` interface. The assignment specifies VCF, so adding an interface upfront would be premature abstraction. If a second input format were added, the natural step would be to extract `IVariantParser`, rename the current classes to `Vcf*Parser` implementations, and inject the parser into the pipeline. The pipeline already operates on `Variant` objects, so the change is local to `parsing/` and the composition root.

**Serializer extensibility.** `VariantJsonSerializer` is a concrete class for the same reason. If another output format (XML, MessagePack) were needed, the refactor would be to extract an `ISerializer` interface, rename the current class to `JsonVariantSerializer`, and inject the serializer into the DAL.

---

## Exit Codes

| Code | Meaning                                     |
|---|---|
| `0` | Success                                     |
| `1` | Configuration error (missing env var, bad CLI args) |
| `2` | Parse error (malformed VCF)                 |
| `3` | Database error                              |
| `4` | Pipeline error                              |
| `5` | Unexpected error                            |

---

## Known Limitations

- **Memory-bound sort.** Sorting happens in memory, so very large files (larger than available RAM) would need external merge sort or insert-then-index.
- **First sample only.** Only the first sample column is parsed. Multi-sample VCFs will have the remaining sample columns ignored.
- **Non-standard contigs.** Unknown chromosome names (e.g. `chrUn_GL000220`) are rejected and the line is skipped.
- **No resume.** A failed import has to be restarted from scratch. Re-running on a non-empty table will fail (no upsert logic).
- **Single connection.** Only one PostgreSQL connection is used. This matches the assignment scope but would not scale to concurrent imports.