#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <variant>

#include "domain/chromosome.h"

namespace vcf::domain {

// Typed value for INFO/FORMAT fields per VCF spec:
// - bool     → Flag
// - int64_t  → Integer
// - double   → Float
// - string   → String, Character, or multi-value (comma-joined)
using FieldValue = std::variant<bool, int64_t, double, std::string>;

struct Variant {
    Chromosome  chromosome;
    int64_t     position{0};
    std::string id;
    std::string ref;
    std::string alt;
    std::optional<double> qual;   // '.' in VCF means missing
    std::string filter;
    std::map<std::string, FieldValue> info;
    std::map<std::string, FieldValue> format;

    // Sorting by (chromosome, position) as required by spec
    bool operator<(const Variant& other) const noexcept {
        if (chromosome < other.chromosome) return true;
        if (other.chromosome < chromosome) return false;
        return position < other.position;
    }
};

}  // namespace vcf::domain