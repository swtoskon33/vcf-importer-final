#include "app/arg_parser.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

#include "core/error.h"

namespace vcf::app {

namespace {

void print_usage(const char* program) {
    std::cerr
        << "Usage: " << program
        << " --vcf <path> [--threads <N>]\n"
        << "\n"
        << "  --vcf <path>     Path to input VCF file (required)\n"
        << "  --threads <N>    Number of parser threads (default: "
        << std::thread::hardware_concurrency() << ")\n";
}

}  // namespace

CliArgs parse_args(int argc, char* argv[]) {
    CliArgs args;

    // Default thread count
    unsigned int hw = std::thread::hardware_concurrency();
    args.num_threads = (hw > 0) ? hw : 4;

    bool vcf_set = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (arg == "--vcf") {
            if (i + 1 >= argc) {
                print_usage(argv[0]);
                throw ConfigError("--vcf requires a path argument");
            }
            args.vcf_path = argv[++i];
            vcf_set = true;

        } else if (arg == "--threads") {
            if (i + 1 >= argc) {
                print_usage(argv[0]);
                throw ConfigError("--threads requires a number argument");
            }
            try {
                int n = std::stoi(argv[++i]);
                if (n < 1) throw std::invalid_argument("must be >= 1");
                args.num_threads = static_cast<size_t>(n);
            } catch (...) {
                throw ConfigError(
                    std::string("Invalid --threads value: ") + argv[i]);
            }

        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            std::exit(0);

        } else {
            print_usage(argv[0]);
            throw ConfigError("Unknown argument: " + arg);
        }
    }

    if (!vcf_set) {
        print_usage(argv[0]);
        throw ConfigError("--vcf is required");
    }

    return args;
}

}  // namespace vcf::app