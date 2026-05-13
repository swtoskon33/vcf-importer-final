#pragma once

#include <string>
#include <string_view>

#include "core/error.h"

namespace vcf::domain {

class Chromosome {
public:
    static Chromosome from_string(const std::string& s) {
        std::string_view sv = s;

        // Strip "chr" prefix if present (case-insensitive)
        if (sv.size() >= 3 &&
            (sv[0] == 'c' || sv[0] == 'C') &&
            (sv[1] == 'h' || sv[1] == 'H') &&
            (sv[2] == 'r' || sv[2] == 'R')) {
            sv.remove_prefix(3);
        }

        if (sv.empty()) {
            throw ParseError("Empty chromosome value: " + s);
        }

        if (sv == "X")              return Chromosome(23, s);
        if (sv == "Y")              return Chromosome(24, s);
        if (sv == "M" || sv == "MT") return Chromosome(25, s);

        try {
            std::string num{sv};
            size_t consumed = 0;
            int val = std::stoi(num, &consumed);
            if (consumed != num.size()) {
                throw ParseError("Invalid chromosome: " + s);
            }
            if (val < 1 || val > 22) {
                throw ParseError("Chromosome out of range 1-22: " + s);
            }
            return Chromosome(val, s);
        } catch (const ParseError&) {
            throw;
        } catch (...) {
            throw ParseError("Unknown chromosome: " + s);
        }
    }

    int                as_int()    const noexcept { return value_;    }
    const std::string& as_string() const noexcept { return original_; }

    bool operator<(const Chromosome& o) const noexcept { return value_ < o.value_; }
    bool operator==(const Chromosome& o) const noexcept { return value_ == o.value_; }

private:
    Chromosome(int value, std::string original)
        : value_(value), original_(std::move(original)) {}

    int         value_;
    std::string original_;
};

}  // namespace vcf::domain