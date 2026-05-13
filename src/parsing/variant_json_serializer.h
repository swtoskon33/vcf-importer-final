#pragma once

#include <string>

#include "domain/variant.h"

namespace vcf::parsing {

class VariantJsonSerializer {
public:
    // Serializes per-variant metadata into JSON as required by the spec:
    // { "FILTER": "...", "QUAL": ..., "INFO": {...}, "FORMAT": {...} }
    std::string serialize(const domain::Variant& v) const;
};

}  // namespace vcf::parsing