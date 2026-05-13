#pragma once

#include <cstddef>
#include <string>

namespace vcf::app {

struct CliArgs {
    std::string vcf_path;
    size_t      num_threads;
};

// Parses command-line arguments.
// Exits with usage message if required args are missing.
CliArgs parse_args(int argc, char* argv[]);

}  // namespace vcf::app